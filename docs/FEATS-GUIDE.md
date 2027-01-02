# Feats and class-feature integration

[Documentation index](../README.md#documentation)

Current entry points for feat and class-feature documentation. The linked class pages describe progression; the decision register preserves approvals. Original delivery acceptance, test revisions and superseded UI proposals are linked in the historical records beneath each topic.

## Contents

- [Original rules](#docs-original-classes)
- [Alert](#alert)
- [Ability Score Improvement](#asi-conformance)
- [Champion](#champion)
- [Fighting Style choices](#fighting-style-routes)
- [Light attacks and Two-Weapon Fighting](#light-attacks)
- [Medicine and Tactical Mind](#medicine-tactical-mind)
- [Rogue attacks](#rogue-attacks)
- [Wizard Scholar](#scholar)
- [Skilled](#skilled)
- [Thrown weapons](#thrown-weapons)
- [Weapon mastery](#weapon-mastery)

<a id="docs-original-classes"></a>
## Original rules

Most of this guide describes the SRD 5.2.1 module: its feats, its twelve
classes, the **Level up** advancement button and its conversion of the originals'
items. A game played under the original rules has none of these; it uses each
game's own classes, tables and items. See
[Original creation](CAMPAIGN-GUIDE.md#docs-original-creation),
[Adjusting D&D attributes](CAMPAIGN-GUIDE.md#docs-original-rules-modify-character),
[exceptional Strength](CAMPAIGN-GUIDE.md#exceptional-strength-follows-add),
[the Strength spell](CAMPAIGN-GUIDE.md#strength-spell-fighter-types) and
[Readying items](CAMPAIGN-GUIDE.md#docs-original-rules-readying-items).

Under the original rules the Class step of creation shows what the rules give
each class in the game being played (`original_class_facts.h`):

- the weapons, body armor and shields it may ready, and how it reads
  magic-user and cleric scrolls, from the game's own item data;
- the equipment and spells a new character starts with. *Pools of Darkness*,
  *Treasures*, *Death Knights* and *Dark Queen* give starting equipment, and
  *Champions* gives it to a knight; the other D&D games give none;
- a paladin's Protection from Evil, in every fight and every game;
- in the *Krynn* games, what each phase of a robed magic-user's moon does
  (more spells memorized, caster level, saving throws) and what each deity
  gives its cleric;
- the least Wisdom or Intelligence at which the class has spells of each
  spell level;
- the highest level it reaches: the lowest of its race's limit (some depend
  on a score), the game's cap on the class and the end of its experience
  table. Only *Gateway* and *Treasures* cap a class whatever the race:
  *Gateway* clerics, druids and magic-users at 6, rangers at 7 and the rest
  at 8; *Treasures* clerics at 10, druids at 12 and the rest at 11.

A single-class character earns 10% more experience when its prime ability is
above 15 (a paladin or ranger needs each of its prime abilities above 15; in
some games a cleric's Wisdom of 15 is enough). A multi-class character earns
no bonus. The Attributes step and the character sheet show the bonus
(`experience_share`, `experience_bonus_ability` in `original_rules.h`).

Levels are gained at training halls, not with the **Level up** button
([Manual advancement](#docs-advancement)).

<a id="alert"></a>
## Alert

Alert adds proficiency to Initiative. Before the first turn, an eligible holder may keep the result or swap with an eligible willing ally; neither participant may be Incapacitated. The rules module validates the choice and preserves the remaining holders, totals and RNG in the combat checkpoint. The approved dialog and its keyboard behavior are recorded under ALERT-1 in [the decision register](SRD-CONTENT-REFERENCE.md#docs-srd-decisions).

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#alert).

<a id="asi-conformance"></a>
## Ability Score Improvement

Ability Score Improvement uses the normal level-up entitlement and allocation controls. Preserve the feat’s eligibility, score cap and repeatability rules; see [advancement](FEATS-GUIDE.md#docs-advancement). The original conformance record and independent native/UI checks are retained in the historical source linked below.

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#asi-conformance).

<a id="champion"></a>
## Champion

Champion grants Improved Critical and Remarkable Athlete, including the optional movement after a critical hit. See [Fighter](FEATS-GUIDE.md#docs-fighter) for progression through level 15. Combat offers the rules-owned free-movement budget and completes or cancels that movement before unrelated actions; the historical record preserves the approved controls and tests.

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#champion).

<a id="fighting-style-routes"></a>
## Fighting Style choices

Fighter, Paladin and Ranger receive Fighting Style choices through their class entitlements. Starting choices and later replacements use the shared training and advancement services. See [Fighter styles](FEATS-GUIDE.md#docs-fighter-styles), [Archery](FEATS-GUIDE.md#docs-archery), [Great Weapon Fighting](FEATS-GUIDE.md#docs-great-weapon-fighting), [Paladin](FEATS-GUIDE.md#docs-paladin) and [Ranger](FEATS-GUIDE.md#docs-ranger).

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#fighting-style-routes).

<a id="light-attacks"></a>
## Light attacks and Two-Weapon Fighting

Light attacks require the qualifying attack and a different eligible weapon. Nick changes the action used by the extra attack, and Two-Weapon Fighting changes its damage modifier. Equipment changes and attack legality belong to the rules module; Core applies inventory transactions. The original acceptance and approved hand-equipment controls are preserved in the historical source. See [weapon properties](FEATS-GUIDE.md#docs-weapon-catalog) and [Fighting Styles](FEATS-GUIDE.md#docs-fighter-styles).

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#light-attacks).

<a id="medicine-tactical-mind"></a>
## Medicine and Tactical Mind

The Help action can stabilize a nearby dying creature using its helper’s Wisdom/Medicine check. Fighter Tactical Mind can improve a failed ability check, spending Second Wind only when the revised result succeeds. See [Fighter](FEATS-GUIDE.md#docs-fighter) and [recovery](RECOVERY-GUIDE.md). Q38/Q39 and the original acceptance evidence are retained in the decision register and historical record.

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#medicine-tactical-mind).

<a id="rogue-attacks"></a>
## Rogue attacks

Sneak Attack and Steady Aim are reached through ordinary Rogue progression. Sneak Attack now applies automatically when eligible under AUTO-1; the old optional-hit prompt is historical. Current class progression, Thief and Cunning Action are in [Rogue](FEATS-GUIDE.md#docs-rogue), [Sneak Attack](FEATS-GUIDE.md#docs-sneak-attack), [Cunning Action](FEATS-GUIDE.md#docs-cunning-action) and [Hide](FEATS-GUIDE.md#docs-hide).

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#rogue-attacks).

<a id="scholar"></a>
## Wizard Scholar

At Wizard level 2, Scholar grants Expertise in one eligible proficient skill: Arcana, History, Investigation, Medicine, Nature or Religion. The selection retains its class source and uses normal advancement and skill-check evaluation. See [Wizard](FEATS-GUIDE.md#docs-wizard); SCHOLAR-1 and its original UI/persistence verification remain in the historical record.

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#scholar).

<a id="skilled"></a>
## Skilled

Skilled grants three distinct skills not already held and is repeatable through eligible feat entitlements. Tool proficiencies were removed by DM-1; the original mixed skill/tool proposal is historical. Choices use the normal advancement flow and sourced grants. See [training](FEATS-GUIDE.md#docs-training), [advancement](FEATS-GUIDE.md#docs-advancement) and [decisions](SRD-CONTENT-REFERENCE.md#docs-srd-decisions).

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#skilled).

<a id="thrown-weapons"></a>
## Thrown weapons

SRD thrown-weapon attacks require the weapon in the character’s inventory.
Under SIMPLIFY-1, throwing does not remove it, change which hand holds it, or
create a recovery pickup: `Session::throw_weapon` in
[`session_items.cpp`](../src/OpenGold.Rules.Srd5/src/session_items.cpp) attacks
using that item without consuming it. Acid, Oil and Alchemist’s Fire are separate
consumables and do spend their inventory count. This describes the SRD module;
Original-rule campaigns apply their own weapon and ammunition rules
([Readying items](CAMPAIGN-GUIDE.md#docs-original-rules-readying-items)). See
[the ammunition policy](#docs-ammunition) and
[SIMPLIFY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-simplify-1-2026-09-30-tabletop-time-and-body-simulation).

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#thrown-weapons).

<a id="weapon-mastery"></a>
## Weapon mastery

Mastery choices come from class entitlements and are validated against the selected weapon kind and proficiency. The eight properties are Cleave, Graze, Nick, Push, Sap, Slow, Topple and Vex. Their outcomes are decided by the SRD module; the UI presents its available choices. See [weapon catalog](FEATS-GUIDE.md#docs-weapon-catalog), the individual class pages, and [coverage](RECOVERY-GUIDE.md#docs-srd-coverage). The full property acceptance, approved controls and integration evidence remain available in the historical record.

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#weapon-mastery).

## Consolidated topics

- [Manual advancement](#docs-advancement)
- [Unlimited ranged ammunition — approved SRD exception](#docs-ammunition)
- [Archery feat](#docs-archery)
- [SRD armor catalog and starting training](#docs-armor)
- [Acolyte and Soldier fixed training](#docs-background-training)
- [Barbarian](#docs-barbarian)
- [Bard](#docs-bard)
- [Starting class skill choices](#docs-class-skills)
- [Cleric](#docs-cleric)
- [Rogue level two and Cunning Action](#docs-cunning-action)
- [Druid](#docs-druid)
- [Fighter starting Fighting Style](#docs-fighter-styles)
- [Fighter](#docs-fighter)
- [Great Weapon Fighting](#docs-great-weapon-fighting)
- [Heavy weapons](#docs-heavy-weapons)
- [Hide](#docs-hide)
- [Replacing choices on gaining a level](#docs-level-swaps)
- [Magic Initiate](#docs-magic-initiate)
- [Original magic items](#docs-magic_items)
- [Monk](#docs-monk)
- [Paladin](#docs-paladin)
- [Ranger](#docs-ranger)
- [Rogue](#docs-rogue)
- [Sage fixed training](#docs-sage-training)
- [Savage Attacker](#docs-savage-attacker)
- [Sneak Attack](#docs-sneak-attack)
- [Sorcerer](#docs-sorcerer)
- [Species](#docs-species)
- [Skill grants](#docs-training)
- [Warlock](#docs-warlock)
- [SRD weapon catalog](#docs-weapon-catalog)
- [Wizard](#docs-wizard)


<a id="docs-advancement"></a>
## Manual advancement

Under the original rules there is no **Level up** button: a character gains a level
only at a training hall, one level per visit, and each game's own tables set
its level limits ([The original rules](CAMPAIGN-GUIDE.md#docs-original-rules)).
The rest of this section describes the SRD rules.

When a living character of any class has enough XP, a **Level up** button
appears wherever the character is shown and may level up:

- in the party roster, at the lower right of the character's row, and under the
  roster beside **Make leader** for the selected character;
- in the exploration party list, beside the character's name;
- on the character's sheet opened from the exploration party list, beside
  **Change portrait…**. The sheet steps aside while the level-up window is open
  and comes back when it closes.

XP alone never changes a level. **Level up** opens a window to preview the
next level's HP, select spells and other choices, and choose a feat or ability
points when the class gains one.
**Confirm** applies one level; **Cancel**, Escape and closing the window change
nothing, discarding the choices made so far. The keyboard then returns to the
button that opened the window. If another level is available, the button
remains. Advancement is blocked during combat and unfinished exploration
events, and no button shows there.

Single-class levels 2–15 are supported, with the SRD's XP thresholds (300 for
level 2, 900, 2,700, 6,500 and on to 165,000 for level 15). Level 15 is the
game's cap for every class
([LEVELS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-2-2026-10-15-level-cap-15)). HP uses the
fixed average after first level, includes retroactive Constitution changes and preserves the existing HP deficit. Each new level adds
its HP using the previous Constitution modifier (minimum one), then applies any
new modifier increase once per attained level. Earlier minimum-one gains are
retained. For example, a Human Wizard starting with Constitution 3 has 2, 3 and
4 maximum HP at levels 1–3; a level-four +2 Constitution increase yields 9 HP.
Dwarven Toughness adds one HP per level. Existing resource
expenditure is preserved; only new capacity is added. An unconscious character
does not become conscious merely by leveling. No XP is deducted.

<a id="docs-advancement-available-choices"></a>
### Available choices

- **Ability points:** at levels 4, 8 and 12 (also 6 and 14 for a Fighter and 10
  for a Rogue), add two points to one ability or one point to
  two abilities, with a maximum score of 20. Scores, modifiers, saves and derived
  combat values are rebuilt together.
  The modifier dialog attributes these points to the level at which Ability
  Score Improvement was acquired, separately from the original background bonus.
- **Defense:** Fighter choice at those levels; +1 AC while wearing armor.
- **Savage Attacker:** choice at those levels for a character who does not already have
  it from Soldier. Once per turn on a weapon hit, choose whether to roll damage
  twice, then keep either result. Soldier grants the same decisions, including
  opportunity attacks. See [Savage Attacker](FEATS-GUIDE.md#docs-savage-attacker).
- **Checkbox pages:** a choice of several picks (Skilled, Metamagic, Eldritch
  Invocations) has its own page after the first.
- **Replace:** a class that may swap a cantrip, spell, invocation or Metamagic
  option on gaining a level does so on the Replace page; see
  [level swaps](FEATS-GUIDE.md#docs-level-swaps).
- **Spells:** the last page. Prepared casters see their prepared spells, earlier
  ones locked (see [Cleric preparation](SPELLCASTING-GUIDE.md#cleric-preparation)); the Wizard's
  spellbook gains two spells per level (see [Wizard](FEATS-GUIDE.md#docs-wizard)). A spell the
  game cannot cast yet is disabled.

Each class takes the SRD's one subclass for it at level 3. Slots by level and
casting from higher slots are in [spell slots](SPELLCASTING-GUIDE.md#docs-spell-slots); each class's
features by level are on its page, linked from the
[player overview](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/PLAYER-OVERVIEW.md#current-status).

<a id="docs-advancement-multiclassing"></a>
### Multiclassing

The dialog's **Class** row, under the title, chooses the class the level is
taken in ([MULTI-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-multi-1-2026-11-05-multiclassing)). It
starts on the character's starting class at its next level, then lists its
other classes and every other class at level 1. A class needs 13 in its primary
ability and in those of each class the character has (Strength or Dexterity
for a Fighter); one whose scores fall short is greyed out with them named.
Picking another class shows that class's own choices for its new level, and the
title names the result ("Level 4: Fighter 3, Rogue 1").

- **Experience and Proficiency Bonus** follow the total level, capped at 15.
- **Hit Points**: the new class's fixed average plus Constitution. A Hit Point
  Die spent on a rest is the largest the character has left, so the dice left
  are always its smallest, and a Long Rest gives back all of them.
- **A new class** brings its level-one features and part of its training:
  Martial weapons, armor and Shields as the SRD lists for each, and one skill
  for a Bard (any), Ranger or Rogue (from its list). Its level-one choices
  come with it: a Fighter's Fighting Style and Weapon Mastery, a Rogue's
  Expertise, a Cleric's or Druid's Order, a Warlock's invocation, and a
  caster's cantrips and spells. A class taken later gives no saving throws.
- **Class features** come at that class's own levels, the subclass at its
  level 3. Extra Attack from two classes gives one extra attack (a Fighter's
  Two Extra Attacks aside); two ways to compute Armor Class (a Monk's and a
  Barbarian's Unarmored Defense) give the higher; a Cleric / Paladin has the
  higher of the two classes' Channel Divinity uses.
- **Spells**: each class prepares its own, at its own level, and casts them
  with its own ability; a spell on two of the character's lists uses the better
  ability. One Spellcasting class keeps its own slot table; two or more add their
  levels, a Paladin's and a Ranger's at half rounded up, on the Multiclass
  Spellcaster table. A Warlock's Pact Magic slots join them, and a Short Rest
  gives back as many of their level as Pact Magic has. A rest prepares spells in
  one section for each class. Cantrips grow with the total level.

Rules use the [official SRD 5.2.1](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf),
including its current Healing Word and Savage Attacker mechanics. Existing pack
attribution applies; original game resources are loaded locally.

<a id="docs-advancement-saves-and-verification"></a>
### Saves and verification

Campaign saves record each confirmed choice and reconstruct the resulting
sheet and Constitution history through the rules module; see
[saves](CAMPAIGN-GUIDE.md#docs-saves-save-versions-and-migration). Spent resources and death-save counters
persist. Profiles carry HP history and grants.
Campaign saves explicitly store acquired grants with stable feature/feat IDs,
source IDs, acquisition levels and named choices. Soldier's Savage Attacker is a
level-one `background:soldier` grant. A level-four selection records
`class:<id>:ability_score_improvement`, even when the chosen feat is Defense or
Savage Attacker. Ability Score Improvement records each chosen ability and amount.
A source can only spend its entitlement once; nonrepeatable feats cannot be
acquired twice. Defense requires the recorded Fighting Style feature. ASI is
repeatable under the SRD, with one entitlement per level that grants it.

Advancement adds only the newly acquired Hit Die, preserving previous dice
expenditure in the rules continuation; see [rest resources](RECOVERY-GUIDE.md#rest-resources).

Campaign saves and profiles also store skill and Expertise grants.
Advancement refreshes skill totals after ability changes; training choices are
described in [training support](FEATS-GUIDE.md#docs-training).

Existing Second Wind, Spellcasting, Unarmored Defense, Dwarven Toughness and
Goliath speed have source records. Fighting Style records the existing Defense
prerequisite; its level-one selection and replacement are in [Fighting Styles](FEATS-GUIDE.md#docs-fighter-styles).
This does not add unimplemented class features, Origin feats or Human choices.
New grant records must agree with creation and leveling history on load.

Ability-adjustment sources are also reconstructed from creation and advancement
choices. Each records its source ID, acquisition level
and ability amounts. This presentation correction introduced no profile or campaign format change.
Standalone combat checkpoints retain second-level slots,
per-turn spell/feat usage, timed effects, presentation facing, pending movement
reactions, involuntary overlap during allied transit, remaining Hit Dice, mortality recovery clocks and sourced Temporary HP.

From PowerShell:

```powershell
.\build-opengoldbox.cmd
.\demos\review-character.cmd --advancement-check
.\demos\review-character.cmd --level-up-review
```

The automated check exercises real roster and town buttons, Cancel, invalid
points, HP preview, spell/feat confirmation and disappearance of the button at
the level cap. It writes local captures to `checks/level-up-*.png` in the user data folder
and exits.
The review command opens an isolated three-character level-3 fixture with enough
XP for level 4, then leaves the controls available for manual inspection. Its
saves use a separate profile under `user-data/level-up-review-profile`.
Both game and demo advancement checks verify separate background/feat lines in
the existing modifier dialog and identical text after campaign reconstruction.

Native advancement tests cover every class, transactional rejection,
Constitution HP history (including low scores and odd/even modifier boundaries),
Defense AC, Savage Attacker damage, spell action
budgets, second-level resources and campaign/combat save reconstruction.

[Feature-grant regressions](../tests/feature_grant_tests.cpp) cover Soldier creation
across all twelve classes, separate advancement entitlements and choices,
prerequisites, duplicates, forged sources and malformed saved choices.

Rules 0.6.15 also persists Orc Adrenaline Rush uses and pending Temporary HP
replacement; see [Temporary HP](RECOVERY-GUIDE.md#temporary-hp).

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/ADVANCEMENT.md).

<a id="docs-ammunition"></a>
## Unlimited ranged ammunition — approved SRD exception

On 2026-09-25 the user explicitly replaced #57's ammunition tracking requirement:

> Let's do away with ammunition for ranged weapons and assume, if they have the
> weapon, they also have the ammunition.

Ranged ammunition is therefore unlimited. A character needs the weapon, not a
matching ammunition stack. Firing does not select or consume inventory ammunition;
there is no ammunition recovery decision, recovery calculation or recovery time.
The proposed Ranged feedback changes and recovery dialog are withdrawn. This
retains existing gameplay rather than introducing an ammunition system.

This is a deliberate exception to SRD 5.2.1's expenditure/recovery rules, not a
claim to implement them. [#57](https://github.com/stdarg/OpenGoldBox/issues/57) is no
longer planned under the changed requirement. Other weapon properties remain
separate. Since [SIMPLIFY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-simplify-1-2026-09-30-tabletop-time-and-body-simulation)
(2026-09-30), [Thrown weapons](FEATS-GUIDE.md#thrown-weapons) are treated the same way: a
throw never removes, drops or spends the weapon, which stays held or carried.
Existing action costs, attack rolls, damage, range, proficiency, grip
and shield behavior remain in effect.

<a id="docs-ammunition-no-ammunition-items-2026-10-23"></a>
### No ammunition items (2026-10-23)

The user went further on 2026-10-23: "We're not dealing with ammo. You buy darts
and you have them. You buy a bow, but not arrows. Keep javelins and darts, but
all other ammo should be removed from the game." Arrows and quarrels, plain,
silver or magic (original item types 73 and 28, `original_item::is_ammunition`),
no longer exist in the game under the SRD rules:

- Shops skip them even when a `data/shops` record lists them. The Shop & Temple
  Manager omits them.
- Fixed treasure lists and monsters' gear leave them out, and a random treasure
  roll for them is rolled again.
- Starting kits hold a bow or crossbow and no ammunition.
- A carried bow is drawn to shoot without them. A shot has the bow's own magic:
  Arrow +1 is gone, and Protection From Normal Missiles stops a shot from a bow
  without magic.
- Campaign format 38 drops older saves, which could hold arrows.

Darts and javelins stay: they are thrown weapons, not ammunition. Each ranged
weapon still records the kind it shoots, which tells a firearm from a bow for
Weapon Mastery.

<a id="docs-ammunition-verification"></a>
### Verification

- `opengold_weapon_catalog_tests` exercises all 38 weapons, including all nine
  ammunition weapons, for all twelve classes without supplying ammunition.
  Normal/critical/miss attacks, range, action expenditure, stale-command rejection
  and combat save continuation are covered.
- `opengold_fire_and_acid_tests` draws a carried bow with no arrows, and checks
  that a plain longbow's shot cannot touch a target warded by Protection From
  Normal Missiles while a Longbow +1's can.
- `opengold_thrown_weapon_tests` verifies that throwing keeps the weapon.

The 2026-09-25 checks ran on runtime `a45b417`; the ammunition item test they
included was removed with the items.

<a id="docs-ammunition-execution-record"></a>
### Execution record

One batch and owner, branch `codex/srd-ammunition`; no new issues/tasks/agents.
Recorded Astra/high assignment was retained for the save-compatibility work;
actual settings were not independently verified and no model/runtime switch
occurred. Preparation began 17:58:09 UTC; prior-writer captures committed in
`372a856`; inventory compatibility committed in `a45b417` around 18:18 UTC.
Then execution awaited AMMO-1/AMMO-2. The user's explicit requirement change was
handled around 18:51 UTC, before the original 18:58:09 checkpoint. The initial
fixture experiment used unsupported authored keys and was corrected to use
original-item acquisition before freezing; no production codec or compatibility
check was weakened. Preparation is not counted as delivery of SRD ammunition
tracking, and administrative closure is not a new implemented feature.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/AMMUNITION.md).

<a id="docs-archery"></a>
## Archery feat

[SRD 5.2.1 p. 87](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=87)
gives Archery a +2 attack-roll bonus with Ranged weapons. It requires the Fighting
Style feature and is not repeatable. The weapon category matters: darts qualify;
throwing a dagger, handaxe, javelin, light hammer, spear or trident does not.
The bonus changes neither damage nor natural-roll critical/miss behavior.

This increment under [#78](https://github.com/stdarg/OpenGoldBox/issues/78) adds
Archery to the existing level-four feat selector. Fighters have the prerequisite;
Clerics and Wizards see it unavailable. Current character creation gives all
twelve classes their existing entitlement data; it does not invent Fighting Style
for other classes. Selection replaces the level-four ability improvement, records
`feat:archery` with `class:fighter:ability_score_improvement` at level four and
retains the existing preview/confirmation behavior. No new layout is introduced.
The selector and character-sheet feat name are translated into Spanish and French.

The rules derive the bonus from the validated feat grant and equipped weapon
category. The combat log reports the resulting attack bonus. Unarmed fallback,
thrown melee weapons and spell attacks do not gain it. Range and other attack
Disadvantage still apply. Action Surge permits another eligible attack normally;
Savage Attacker's saved damage choice retains the Archery attack bonus.

Profiles carry an Archery feature bit and validate their mask against grant
provenance, prerequisite and nonrepeatability. Archery campaigns and combat
continuations reload canonically.

[Native checks](../tests/archery_tests.cpp) cover current entitlement selection,
rejected-command atomicity, independent attack bonuses and natural-roll outcomes
across all ten Ranged weapons, six thrown melee exclusions, long range, an exact
hit threshold, Savage Attacker, Action Surge and saves.
The existing Godot advancement check additionally selects and confirms Archery
for a Soldier Fighter and reloads the acquired grant alongside Savage Attacker.

Rules 0.6.53 completes the other supported source routes: starting Fighter
selection, Fighter replacement at gained levels 2–4, and Paladin/Ranger level-two
acquisition. All three classes can choose Archery as a distinct level-four feat
when they do not already possess it. Provenance, nonrepeatability and the actual
Ranged weapon effect share the same rules implementation.

See the [style-route packet](FEATS-GUIDE.md#fighting-style-routes) for current acceptance,
save formats and evidence. The class trackers have since delivered the other
styles, mastery and cantrip alternatives, and multiclassing
([MULTI-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-multi-1-2026-11-05-multiclassing)).

Verification: 41 native/tool regression checks pass, followed by the final
focused Archery checks for stale-command atomicity, forged feature masks and
old-version checkpoint rejection. All 16 Godot runtime checks and seven native
fixture prerequisites pass. The actual advancement check confirms and reloads
Archery; English/Spanish dialogs were rendered and inspected at 1120×800 and
1920×1080. Main/demo extensions build and 750 localization messages validate.
The advancement test's existing bonus-source assertions now use translated
message templates so that the same checks can run in Spanish.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/ARCHERY.md).

<a id="docs-armor"></a>
## SRD armor catalog and starting training

[EQ01 / #53](https://github.com/stdarg/OpenGoldBox/issues/53) implements the twelve
armor suits and Shield in [SRD 5.2.1 p. 92](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf).
The private rules catalog records category, AC, Strength threshold, Stealth
penalty, weight, copper-piece cost and don/doff time. Existing saved keys for
Leather, Chain Mail and Shield remain unchanged.

Light armor adds the full Dexterity modifier. Medium armor adds no more than
+2, while retaining negative modifiers. Heavy armor ignores Dexterity. Chain
Mail reduces speed by 10 feet below Strength 13; Splint and Plate do so below
15. Ring Mail has no Strength threshold. These rules apply to Dwarves too.
A trained Shield adds +2 AC; an untrained Shield gives no AC bonus and does not
prevent spellcasting. One suit and one Shield are allowed, subject to free hands
for wielding; spells need no free hand ([CLASS-11](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-11-2026-10-06-no-spell-components)).
Armor replaces unarmored class AC calculations. Barbarian unarmored AC still
works with a Shield; Monk unarmored AC does not.

Starting training follows the twelve class tables:

| Classes | Training |
| --- | --- |
| Fighter, Paladin | Light, Medium, Heavy, Shield |
| Barbarian, Cleric, Ranger | Light, Medium, Shield |
| Druid | Light, Shield |
| Bard, Rogue, Warlock | Light |
| Monk, Sorcerer, Wizard | None |

Druid Warden and Cleric Protector add training as class choices; this table
describes starting core traits. A class taken later gives part of its training
([MULTI-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-multi-1-2026-11-05-multiclassing)): Light armor from
a Bard, Cleric, Druid, Fighter, Paladin, Ranger, Rogue or Warlock; Medium armor
from a Cleric, Fighter, Paladin or Ranger; Shields from a Barbarian, Cleric,
Druid, Fighter, Paladin or Ranger.
Untrained suits impose Disadvantage on Strength and
Dexterity D20 Tests, including actual initiative and weapon attacks, and
prevent casting. Saving throws use the existing shared modifier resolver.
The equipped ability-check query combines training with these penalties and
armor-specific Dexterity (Stealth) Disadvantage. Alternate-ability Stealth
checks do not receive the armor-specific penalty. Sourced Advantage remains a
separate flag so a roll can cancel opposing modifiers. Campaign skill
actions consuming this query were dropped ([#172](https://github.com/stdarg/OpenGoldBox/issues/172), SCOPE-2).

Existing inventory equip/unequip and Modifiers presentation support every
catalog key. Explanations and names are localized in English, Spanish and French.
Campaign tests equip each entry, reject conflicting armor, retain spent
resources and wounds, save/reconstruct, and adapt the same equipment into the
next encounter. Original campaign item conversions and prices are preserved;
this increment does not reinterpret unsupported original armor or award
starting packages; under the SRD rules characters buy their gear
([START-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-start-1-2026-10-11-starting-gold-as-the-original-game-gave-it)).
Under the original rules some games give starting items
([Original rules](#docs-original-classes)).

Donning/removal is instantaneous in the inventory flow. Don/doff timing is not
planned ([#198](https://github.com/stdarg/OpenGoldBox/issues/198), SCOPE-1). In
combat, taking off a shield to use a bow takes the Utilize action.
No new controls or in-combat save access are introduced here.

The previously missing Chain Mail Stealth penalty derives from the equipped
item; no saved resources or choices are replaced.

[armor_catalog_tests.cpp](../tests/armor_catalog_tests.cpp) checks the independent
[source table](../tests/fixtures/armor-srd-5.2.1.tsv), all 156 class/equipment
combinations in real combat, AC/Strength boundaries, ability checks, saving-throw
penalties, spell restrictions, shields, stale commands and campaign continuation.
The Godot localization checks cover readable armor names and Stealth explanations.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/ARMOR.md).

<a id="docs-background-training"></a>
## Acolyte and Soldier fixed training

[#212](https://github.com/stdarg/OpenGoldBox/issues/212) supplies Acolyte Insight and
Religion, and Soldier Athletics and Intimidation. Acolyte's Calligrapher's Supplies
and Soldier's Gaming Set were removed with all tool proficiencies
([DM-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-dm-1-2026-09-30-tools-languages-and-dm-adjudicated-spells)).
The source is [SRD 5.2.1 p. 83](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=83).
Each grant records its background source and acquisition at level one.

All twelve starting classes receive the fixed grants. Rogue Expertise can select
these skills through its existing choice group. Overlapping class/background
proficiency applies once; Expertise doubles proficiency.
Changing backgrounds retains valid choices and clears Expertise that loses its
prerequisite proficiency. Presets use the existing deterministic training choices.

Existing Training and character-sheet controls show names, modifiers and sources
in English, Spanish and French. No new layout or control behavior is introduced.

Profiles reject missing or forged background grants. Campaign saves reconstruct
the fixed grants alongside explicit choices, wounds, resources, equipment and
advancement.

[Training tests](../tests/training_tests.cpp) cover all classes,
Expertise, independent check totals, profile validation and level-four
ability improvements. [Godot checks](../tests/training_view_tests.gd) cover the
actual choice groups, background switching, keyboard access and final party sheet.

Acolyte's Magic Initiate (Cleric) is delivered; see [Magic Initiate](FEATS-GUIDE.md#docs-magic-initiate).
Starting gold replaced the equipment packages ([START-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-start-1-2026-10-11-starting-gold-as-the-original-game-gave-it)).
Soldier #64 retains Savage Attacker. This
original increment completed only the fixed skill grants.

Verification: all 40 native/tool regression checks pass; the final focused
training check also verifies valid preceding PC15 Sage profiles. All 16 Godot
runtime checks and seven native fixture prerequisites pass. The actual Training
creation/party flow passes, with both backgrounds rendered and inspected at
1120×800 and 1920×1080 in English and Spanish. Main and demo extensions build;
747 localization messages validate. Scope/architecture review and diff checks pass.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/BACKGROUND-TRAINING.md).

<a id="docs-barbarian"></a>
## Barbarian

Levels 1–4 of the SRD 5.2.1 Barbarian (pp. 28–30). Weapon Mastery and
Unarmored Defense came earlier; see [Armor](FEATS-GUIDE.md#docs-armor).

<a id="docs-barbarian-rage-level-1"></a>
### Rage (level 1)

- **Rage** (Bonus Action, not in Heavy armor): two uses at levels 1–2, three
  from level 3; one returns on a Short Rest, all on a Long Rest. The uses share
  the character's Channel Divinity store, which no Barbarian has, so vitals and
  checkpoints keep their format.
- While **Raging** (shown as a condition): Resistance to Bludgeoning, Piercing
  and Slashing damage; Strength-based weapon and unarmed hits deal 2 more
  ("Rage adds 2 damage."); Advantage on Strength saves; no spells (none are
  offered) and no Concentration (entering a Rage ends it).
- It lasts until the end of the Barbarian's next turn. An attack roll against
  an enemy on its turn extends it, so does a thrown Acid, Alchemist's Fire or
  Oil that makes an enemy save, and so does **Extend Rage** (a Bonus Action
  offered on a later turn). It ends early when the Barbarian is Incapacitated
  or drops to 0 Hit Points.
- Advantage on Strength checks applies to the Athletics checks the game
  rolls: escaping Entangle, Web or Ensnaring Strike, and swimming in a Tsunami.
- Not modeled: the 10-minute limit (no fight lasts that long) and donning armor
  mid-Rage.
- The computer rages before it fights. Rage and Extend Rage sit in the Bonus
  Action list.
- Verification: `opengold_barbarian_tests` (the Bonus Action and its use, the
  Rage Damage, a checkpoint, Resistance, extension by attack, by a thrown
  flask's save and expiry, the escape check's Advantage, no Rage in Heavy armor).

<a id="docs-barbarian-levels-24"></a>
### Levels 2–4

- Barbarians now advance to level 4 with the usual fixed Hit Point growth.
- **Danger Sense** (level 2): Advantage on Dexterity saves unless
  Incapacitated.
- **Reckless Attack** (level 2): offered as **Reckless attack** beside each
  melee target while the Attack action's attack (through level 4 the turn's
  first and only one) is Strength-based. Until the start of the Barbarian's
  next turn its Strength attack rolls have Advantage and attack rolls against
  it have Advantage; it shows as **Reckless**.
- **Berserker: Frenzy** (level 3): while raging and reckless, the turn's first
  Strength-based hit deals 2d6 more (a d6 per point of Rage Damage).
- **Primal Knowledge** (level 3): one more Barbarian skill, chosen at level-up
  from those not yet held. Making checks with Strength while raging is cut
  (SRD-DECISIONS).
- A third Rage at level 3; a third Weapon Mastery and a feat or ability points
  at level 4.
- Verification: `opengold_barbarian_tests` (the grants at each level, three
  Rages, Reckless Attack's Advantage both ways, Reckless lasting until the next
  turn and through a checkpoint, Danger Sense's Advantage on Dexterity saves and
  its loss while Incapacitated, Primal Knowledge refusing a held, foreign or
  unknown skill without change, Frenzy's damage),
  `opengold_archery_tests` (Barbarians advance).

<a id="docs-barbarian-levels-515"></a>
### Levels 5–15

A Barbarian reaches level 15, the game's cap and the Training Hall's limit for
every class ([LEVELS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-2-2026-10-15-level-cap-15)). Reckless Attack is offered only with the turn's first
attack roll, as the SRD has it, now that a turn can hold two.

| Level | Gains |
| ---: | --- |
| 5 | Extra Attack; Fast Movement (Speed +10 feet without Heavy armor); Proficiency Bonus +3 |
| 6 | Berserker: Mindless Rage; a fourth Rage |
| 7 | Feral Instinct (Advantage on Initiative); Instinctive Pounce |
| 8 | A feat or ability points |
| 9 | Brutal Strike; Rage Damage +3; Proficiency Bonus +4 |
| 10 | Berserker: Retaliation; a fourth Weapon Mastery |
| 11 | Relentless Rage |
| 12 | A feat or ability points; a fifth Rage |
| 13 | Improved Brutal Strike; Proficiency Bonus +5 |
| 14 | Berserker: Intimidating Presence |
| 15 | Persistent Rage |

- **Extra Attack:** as the [Fighter's](FEATS-GUIDE.md#docs-fighter).
- **Mindless Rage:** entering a Rage ends Charmed and Frightened, whatever
  caused them: spells (Eyebite's panic, Conjure Fey's fright, Dominate,
  Irresistible Dance among them) and monsters (a Mummy's Dreadful Glare, a
  pirate's charm). A Dominated Berserker goes back to its own side. A raging
  Berserker has Immunity to Charmed and Frightened: no charm or fear takes,
  from spells (Charm Person, Compulsion, Fear, Hypnotic Pattern, Eyebite's
  panic, Irresistible Dance, Dominate) or monsters (a pirate's Enthralling
  Panache, a Pirate Captain's charm, a Mummy's Dreadful Glare, Conjure Fey's
  fright). An area spell rolls no save for it; the log says its Mindless Rage
  shrugs the charm or fear off.
- **Instinctive Pounce:** entering a Rage adds half the Speed to the turn's
  movement, to be used at once: any other command first gives up what is left.
  It is ordinary movement and provokes Opportunity Attacks.
- **Brutal Strike:** after Reckless Attack, once a turn, the A cycle offers
  "Brutal Strike (Forceful Blow)" and "Brutal Strike (Hamstring Blow)" for a
  Strength melee attack. It gives up the roll's Advantage (a roll with
  Disadvantage stays an ordinary attack). On a hit it deals 1d10 more damage
  and either pushes the target 15 feet, after which the Barbarian may move up to
  half its Speed straight toward it without provoking (the free-move controls),
  or lowers the target's Speed by 15 feet until the Barbarian's next turn (one
  Hamstring Blow at a time). A push into a wall deals damage
  ([PUSH-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-push-1-2026-10-14-pushed-into-a-wall)).
- **Retaliation:** when a creature within 5 feet damages the Berserker, React
  makes one melee attack against it with the Reaction; Decline keeps it.
- **Relentless Rage:** a raging Barbarian dropped to 0 Hit Points but not
  killed outright makes a Constitution save, DC 10 and 5 more for each earlier
  try since its last Short or Long Rest; on a success it has twice its level in
  Hit Points. It is always tried, before an Orc's Relentless Endurance. The
  rest window and combat resources show the tries left (five: no save passes a
  DC above 30).
- **Improved Brutal Strike:** the A cycle also offers "Brutal Strike
  (Staggering Blow)": the target has Disadvantage on its next saving throw and
  makes no Opportunity Attacks until the start of the Barbarian's next turn;
  and "Brutal Strike (Sundering Blow)": until then, the next attack roll another
  creature makes against it has +5.
- **Intimidating Presence:** a Bonus Action. Each enemy within 30 feet in line
  of sight makes a Wisdom save (DC 8 + Strength modifier + Proficiency Bonus)
  or is Frightened for up to a minute, repeating the save at the end of each of
  its turns. The SRD lets the Barbarian choose the creatures; every enemy is the
  only sensible choice, so no allies are asked about. Once per Long Rest; with
  that use spent, "Intimidating Presence (1 Rage)" spends a Rage use instead.
- **Frightened** (new with Intimidating Presence): while the creature that
  frightens it is alive and in its line of sight, a Frightened creature has
  Disadvantage on attack rolls and ability checks and cannot move to a square
  closer to it. A Halfling's Brave gives Advantage on the saves.
- **Persistent Rage:** when Initiative is rolled while a Rage use is spent, the
  Initiative dialog offers Persistent Rage, as it offers Uncanny Metabolism: all
  Rage uses come back, once per Long Rest. The Rage needs no extending, so
  "Extend Rage" is not offered.
- Verification: `opengold_barbarian_levels_tests` (the campaign's stop at 15,
  four Rages and the fifth at 12, Fast Movement, the level 11–15 grants and
  resources, Reckless Attack only first, Extra Attack, Instinctive Pounce and
  its checkpoint, both Brutal Strike blows and the follow-up move, Retaliation,
  Relentless Rage, Staggering and Sundering Blows, Intimidating Presence and
  Frightened movement, Persistent Rage).

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/BARBARIAN.md).

<a id="docs-bard"></a>
## Bard

Levels 1–15 of the SRD 5.2.1 Bard (pp. 31–35). Charisma is the spellcasting
ability.

<a id="docs-bard-spellcasting-jack-of-all-trades-and-the-college-of-lore"></a>
### Spellcasting, Jack of All Trades and the College of Lore

- Bards prepare spells from the Bard list like Clerics: two cantrips (three
  from level 4) and 4/5/6/7 prepared spells, with full-caster slots, chosen at
  creation and on gaining a level; a Long Rest changes none. The implemented
  Bard spells through level 2 are on the list. On gaining a level one cantrip
  and one spell may be replaced ([Replacing choices](FEATS-GUIDE.md#docs-level-swaps)).
- Creation: `opengold_character_tests` makes a Bard through the ordinary
  creator (three skills, two cantrips, four spells, Bardic Inspiration);
  `opengold_bard_tests` checks the counts and refuses a foreign, repeated,
  level-two or fifth spell.
- **Vicious Mockery** (cantrip): a Wisdom save against 1d6 Psychic; a failure
  also gives Disadvantage on the target's next attack roll before the end of
  its next turn.
- **Starry Wisp** (cantrip, also Druid): a spell attack for 1d8 Radiant; the
  target cannot be Invisible until the end of the Bard's next turn ("Lit").
- **Dissonant Whispers** (level 1): a Wisdom save against 3d6 Psychic, half on
  a success; on a failure the target spends its Reaction moving as far from
  the Bard as its Speed allows, by the safest route: of the farthest squares,
  the one reached past the fewest enemy reaches. Leaving a reach still
  provokes an Opportunity Attack, asked with React and Decline as for any
  move; the flight goes on after it, and then the Bard's turn.
- **Faerie Fire** (level 1, also Druid, Concentration): a 20-foot cube; each
  creature in it that fails a Dexterity save is **Outlined**: attack rolls
  against it have Advantage when the attacker sees it, and it cannot be
  Invisible.
- **Heat Metal** (level 2, also Druid) is on the Bard list from level 3; see
  [Druid](FEATS-GUIDE.md#docs-druid-flame-blade-moonbeam-spike-growth-and-heat-metal).
- **Jack of All Trades** (level 2): + 1 (half the Proficiency Bonus) to
  Initiative, as SRD-DECISIONS keeps it, unless Alert already adds the whole
  bonus.
- **Expertise** (level 2): two skills the Bard is proficient in gain
  Expertise, chosen at level-up (LEVELS-3 replaced SCOPE-2's skip). A saved
  Bard already past 2 keeps loading and simply has none.
- **College of Lore** (level 3): Bonus Proficiencies in three skills chosen at
  level-up, and Cutting Words (below).
- Verification: `opengold_bard_tests` (each spell's save or attack and its
  effect, Advantage against an outlined enemy, the grants at levels 2–4, seven
  prepared spells, Jack of All Trades' +1 to Initiative at level 2 and none on
  top of Alert), `opengold_spell_table_tests` (Bard probes).

<a id="docs-bard-bardic-inspiration-and-cutting-words"></a>
### Bardic Inspiration and Cutting Words

- **Bardic Inspiration** (level 1, Bonus Action): a d6 for an ally within 60
  feet; uses equal the Charisma modifier (at least one), all back on a Long
  Rest. They share Arcane Recovery's store, which no Bard has. A creature holds
  one die at a time, shown as **Inspired**.
- Nobody is asked about either die
  ([BARD-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-bard-1-2026-10-13-bardic-inspiration-and-cutting-words-without-asking),
  rules 0.6.169). The log shows each use and what it changed.
- An inspired creature adds the die to its first failed roll that the die
  could turn into a success: an attack roll (a natural 1 aside), any saving
  throw (including the repeated saves at the end of a turn and Concentration
  saves), and the ability checks rolled in a fight (Medicine to stabilize,
  Athletics to break free of vines). The log reads, for example, "Bardic
  Inspiration adds 4 to Mira's roll, turning it into a success." A roll the d6
  cannot rescue keeps the die for later.
- **Cutting Words** (College of Lore, level 3, Reaction): when an enemy within
  60 feet that the Bard sees hits with an attack roll by less than 6 (a
  critical hit aside), the Bard subtracts its Bardic Inspiration die from the
  roll, spending its Reaction and a use. The log says whether the attack then
  misses. It also answers an enemy's ability check that succeeded by less
  than 6: an Athletics check to break free of vines or webs, or a Search that
  would find a hidden creature of the Bard's side (measured against the
  best-hidden one it would find); the log says whether the check then fails.
  On an enemy's damage roll it is used only when the damage would drop a
  member of the Bard's side, the Bard included, to 0 Hit Points and the d6
  could keep it standing ([CUT-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-cut-1-2026-10-14-cutting-words-against-lethal-damage)).
  The estimate counts the target's resistances and Temporary Hit Points. It
  covers an attack's damage and a ranged hit's added poison, the damage rolls
  the game's monsters make.
- Verification: `opengold_bard_tests` (four uses at Charisma 18, the Bonus
  Action, the die used only on a miss it could rescue, Cutting Words' Reaction
  and use, Cutting Words against a monster's Search and a lethal damage roll,
  the repeated-save and Concentration helpers).

<a id="docs-bard-levels-515"></a>
### Levels 5–15

The Bard advances to level 15, the cap
([LEVELS-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-1-2026-10-14-levels-510),
[LEVELS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-2-2026-10-15-level-cap-15)).

- **Spellcasting** (SRD 5.2.1 p. 31): a full caster's slots; prepared spells
  9, 10, 11, 12, 14, 15, 16, 16, 17, 17 and 18 at levels 5–15; a fourth
  cantrip at 10. The kept Bard spells open with their slots: at 5 Bestow
  Curse, Dispel Magic, Fear, Hypnotic Pattern, Mass Healing Word, Plant
  Growth, Stinking Cloud and Tiny Hut; at 7 Charm Monster, Compulsion,
  Confusion, Dimension Door, Freedom of Movement, Greater Invisibility,
  Phantasmal Killer and Polymorph; at 9 Animate Objects, Dominate Person, Greater Restoration,
  Hold Monster, Mass Cure Wounds, Mislead and Raise Dead; at 11 Eyebite,
  Heroes' Feast, Irresistible Dance and True Seeing; at 13 Arcane Sword,
  Forcecage, Prismatic Spray, Regenerate and Resurrection; at 15
  Befuddlement, Dominate Monster, Mind Blank and Power Word Stun; Slow at 5,
  as for the Wizard, Teleport too ([TELEPORT-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-teleport-1-2026-10-29-teleport-to-a-maps-central-spot)).
- **Compulsion** (level 4, since 2026-10-25): the Bard picks creatures it can
  see within 30 feet one at a time, then casts; each makes a Wisdom save or is
  Charmed (Compulsion) while the Bard concentrates. A Bonus Action, "Compulsion:
  name a direction", aims at a square as an area spell is aimed (the user's
  choice, 2026-10-25); the direction from the Bard to it, to the nearest of
  eight, is the way they go. The aim starts on the nearest foe, so the
  computer sends the charmed away from its Bard. On its next
  turn each charmed creature's only move is the one taking it furthest that
  way, and then it saves again, ending the charm on a success. One that cannot
  move that way saves at the end of its turn. Adaptation: "the safest route"
  is not weighed. `opengold_bard_levels_tests` (compulsion) checks the
  choice, the aimed direction, the computer's aim, the named move, the second
  save and a checkpoint; `opengold_godot_compulsion` aims it through the
  combat window in English and Spanish.
- **Bardic Inspiration's die:** d8 from 5, d10 from 10, d12 from 15, for
  Bardic Inspiration and Cutting Words alike.
- **Font of Inspiration** (5): Bardic Inspiration's uses come back on a Short
  Rest, and **Font of Inspiration (a level-N slot)**, no action, turns a spell
  slot into one more use while some are spent.
- **Magical Discoveries** (Lore 6): a level-up choice of two spells from the
  Cleric, Druid and Wizard lists, cantrips or of level 1 to 3, always
  prepared. On each later level-up the Replace page offers to replace one with
  another from those lists, a cantrip or a spell of a level the Bard has slots
  for ([Replacing choices](FEATS-GUIDE.md#docs-level-swaps)).
- **Countercharm** (7): when the Bard or a creature of its side within 30
  feet fails a save against a spell that Charms or Frightens (Charm Person,
  Charm Monster, the Dominate spells, Hypnotic Pattern, Fear, Eyebite's
  panic, Irresistible Dance, Magic Jar) or a monster's charm or fear (a
  pirate's Enthralling Panache, a Pirate Captain's charm, a Mummy's Dreadful
  Glare), the Bard's Reaction rerolls it with
  Advantage, without asking, as roll effects are used.
- **Expertise** (9): two more skills.
- **Magical Secrets** (10): every spell chosen to prepare, then and on later
  level-ups, may come from the Bard, Cleric, Druid or Wizard lists.
- **Ability Score Improvements** at 8 and 12.
- **Peerless Skill** (Lore 14): when the Bard's own attack roll or ability
  check (an Athletics escape, hiding) fails by no more than its die, the die is
  rolled and added without asking; the use is spent only if it turns the roll
  into a success.
- Verification: `opengold_bard_levels_tests` (the campaign to 15, prepared
  counts, Expertise at 2 and 9, two Magical Discoveries, the features'
  grants, level 5's description, a level-15 round trip, Bardic Inspiration at
  each die, Font of Inspiration, Countercharm against a rival's Charm Person,
  Magical Secrets' Fireball and Spirit Guardians).

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/BARD.md).

<a id="docs-class-skills"></a>
## Starting class skill choices

[#213](https://github.com/stdarg/OpenGoldBox/issues/213) completes the starting skill
choices from the [SRD 5.2.1 Core Traits tables](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf).

| Class | Required choices | Printed page |
| --- | ---: | ---: |
| Barbarian | 2 | 28 |
| Bard | 3, from all eighteen skills | 31 |
| Cleric | 2 | 36 |
| Druid | 2 | 41 |
| Fighter | 2 | 47 |
| Monk | 2 | 49 |
| Paladin | 2 | 53 |
| Ranger | 3 | 57 |
| Rogue | 4 | 61 |
| Sorcerer | 2 | 64 |
| Warlock | 2 | 70 |
| Wizard | 2 | 77 |

Except Bard, each class uses its specified list. Fighter includes Persuasion;
Wizard includes Nature. The rules catalog and independent test expectations
record every permitted skill. Rogue's prior list and dependent Expertise remain
unchanged. A class choice records `skill:<id>` from `class:<id>` at level one.
Duplicate choices and out-of-list skills reject. The list leaves out skills the
character already has from its background or its species' choices (Keen
Senses, Skillful, Versatile's Skilled), so no pick repeats one
([SKILL-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-skill-1-2026-10-14-no-repeated-skill-picks)). When
fewer of the class's skills are left than it chooses, the list offers every
skill not held instead.

<a id="docs-class-skills-player-path"></a>
### Player path

The existing Training checkbox groups show each class's skill list, selection
count and limit. Next requires all supported choices. Keyboard selection keeps
focus; Back and background changes preserve valid selections. Changing class
keeps skills allowed by the new list, in selection order up to its limit, and
records them under the new class entitlement. Other invalid choices clear. Fighter retains the approved Fighting
Style choice. No new control type or independent layout is added.

The shared controls rebind callbacks when a row changes class and retain the
catalog's option order. All 48 presets use the existing deterministic generator
to fill the newly supported choices. Completed sheets list skill bonuses and
translated class sources through the existing Training display.

<a id="docs-class-skills-persistence-and-verification"></a>
### Persistence and verification

Profiles accept the class sources. Campaign saves retain choices, grants,
levels, wounds and spent resources. Rogue's recorded choices remain valid.

Native checks cover every allowed skill for all twelve classes
across all four backgrounds, exact lists/counts, bonus/provenance correctness,
invalid choices and canonical current saves. Existing creator/preset tests retain
Back, pruning and deterministic generation checks.

The Godot Training test switches through every newly supported class list,
selects by keyboard, checks limits, preserves choices on Back and continues the
existing Rogue/Fighter flow. Wizard/Cleric cantrip creation and main/demo party
fixtures now make the required skill selections through their existing controls.

Class tools and Druidic were removed by [DM-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-dm-1-2026-09-30-tools-languages-and-dm-adjudicated-spells). Further Expertise features, spell choices, equipment,
subclasses and higher levels came later, then multiclassing, whose Bard, Ranger
or Rogue level brings one more skill
([MULTI-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-multi-1-2026-11-05-multiclassing)).
This increment does not complete the full starting-class trackers or #29/#52.

Verification: all 41 native/tool regression checks pass, including every class
skill list and all 144 class-to-class preservation cases. All 16 Godot runtime
checks and seven native prerequisites pass. The all-class Training flow,
Wizard/Cleric Spell Choices and class-source displays, main/demo creation checks
and full main/demo party flows pass. English/Spanish Bard and Wizard skill lists
were rendered and inspected at 1120×800 and 1920×1080. Main/demo extensions build;
all 777 localization messages validate.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/CLASS-SKILLS.md).

<a id="docs-cleric"></a>
## Cleric

Milestone [#8](https://github.com/stdarg/OpenGoldBox/issues/8), delivered class by
class ([CLASS-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-1-2026-10-04-finishing-levels-14-for-all-classes)).
SRD 5.2.1 pp. 34–37. Spell preparation, cantrips and Divine Order are described
in [Cleric preparation](SPELLCASTING-GUIDE.md#cleric-preparation).

| Level | Feature | Status |
| --- | --- | --- |
| 1 | Spellcasting, Divine Order | Delivered ([Cleric preparation](SPELLCASTING-GUIDE.md#cleric-preparation)) |
| 2 | Channel Divinity | Delivered (rules 0.6.82) |
| 3 | Cleric Subclass (Life Domain) | Delivered (rules 0.6.83; Aid 0.6.84) |
| 4 | Ability Score Improvement | Delivered earlier |
| 5 | Sear Undead, level-3 spells | Delivered (rules 0.6.213) |
| 6 | Blessed Healer (Life), Channel Divinity 3 | Delivered (rules 0.6.213) |
| 7 | Blessed Strikes, Divine Spark 2d8, level-4 spells | Delivered (rules 0.6.213) |
| 8 | Ability Score Improvement | Delivered (rules 0.6.213) |
| 9 | Level-5 spells | Delivered (rules 0.6.214) |
| 10 | Divine Intervention | Delivered (rules 0.6.214) |
| 11 | Level-6 spells, cantrip damage | Delivered (rules 0.6.215) |
| 12 | Ability Score Improvement | Delivered (rules 0.6.215) |
| 13 | Level-7 spells, Divine Spark 3d8 | Delivered (rules 0.6.216) |
| 14 | Improved Blessed Strikes | Delivered (rules 0.6.216) |
| 15 | Level-8 spells | Delivered (rules 0.6.216) |

<a id="docs-cleric-levels-515"></a>
### Levels 5–15

The Cleric advances to the game's cap of 15
([LEVELS-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-1-2026-10-14-levels-510),
[LEVELS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-2-2026-10-15-level-cap-15),
[LEVELS-3](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-3-2026-10-15-the-open-decisions-of-levels-1115)).

- **Spellcasting:** level-3 slots from 5 (two, three from 6), level-4 slots
  from 7 (one, two from 8); prepared spells 9, 10, 11, 12 at levels 5–8.
- **Level-3 spells** (5): Animate Dead, Beacon of Hope, Bestow Curse, Dispel
  Magic, Magic Circle, Protection from Energy, Remove Curse, Revivify and
  Spirit Guardians, and Mass Healing Word; the Life Domain always prepares
  Mass Healing Word and Revivify. Clairvoyance, Create Food and Water,
  Daylight, Glyph of Warding, Meld into Stone, Sending, Speak with Dead,
  Tongues and Water Walk are cut (LEVELS-1).
- **Level-4 spells** (7): Aura of Life, Banishment, Death Ward, Freedom of
  Movement and Guardian of Faith; the Life Domain always prepares Aura of Life
  and Death Ward. Control Water, Divination, Locate Creature and Stone Shape
  are cut.
- **Sear Undead** (5): Turn Undead rolls a d8 for each point of the Wisdom
  modifier (at least one) once; each Undead that fails its save takes that
  much Radiant damage, and stays turned.
- **Blessed Healer** (Life 6): when a spell cast with a slot restores Hit
  Points to another creature, the Cleric regains 2 + the slot's level.
- **Channel Divinity:** three uses from level 6.
- **Blessed Strikes** (7), chosen in the level-up Training dropdown:
  - **Divine Strike:** once on each of its turns, after a weapon hit, the
    Bonus Action list's smite window offers **Divine Strike (Radiant)** and
    **Divine Strike (Necrotic)**: 1d8 more damage of that type, part of the
    hit (a Critical Hit doubles it). The party AI takes Radiant.
  - **Potent Spellcasting:** the Wisdom modifier is added to the damage of
    Cleric cantrips (Sacred Flame).
- **Divine Spark** rolls 2d8 from level 7.
- **Ability Score Improvement** (8): a feat or ability points.
- **Level-5 spells** (9): one level-5 slot at 9, two at 10; prepared spells
  14 and 15. Contagion, Dispel Evil and Good, Flame Strike, Greater
  Restoration, Insect Plague, Mass Cure Wounds and Raise Dead; the Life Domain
  always prepares Greater Restoration and Mass Cure Wounds. Commune, Geas,
  Hallow, Legend Lore, Planar Binding and Scrying are cut (LEVELS-1).
- **Divine Intervention** (10): once per Long Rest ("Divine Intervention" in
  the resources), a Magic action casts any Cleric spell of level 5 or lower,
  prepared or not, without a slot: the A cycle lists each such spell again as
  "… (Divine Intervention)". A Bonus Action spell cast this way takes the
  Action. Revivify, Raise Dead and Magic Circle are not offered through it.
- **Level-6 spells** (11): one level-6 slot; prepared spells 16 at 11 and
  12. Blade Barrier, Create Undead, Harm, Heal, Heroes' Feast, Sunbeam, True
  Seeing and Word of Recall (below). Find the Path, Forbiddance and Planar Ally
  are cut.
- **Cantrips** deal two dice from level 5 and three from 11 (Sacred Flame 3d8
  at 11), as every class's do (see [Spell slots](SPELLCASTING-GUIDE.md#docs-spell-slots)).
- **Ability Score Improvement** (12): a feat or ability points.
- **Level-7 spells** (13): one level-7 slot; prepared spells 17 at 13 and
  14, 18 at 15. Conjure Celestial, Divine Word, Fire Storm, Regenerate and
  Resurrection (below). Etherealness, Plane Shift and Symbol are cut.
- **Divine Spark** rolls 3d8 from level 13.
- **Improved Blessed Strikes** (14): Divine Strike deals 2d8. With Potent
  Spellcasting, after a Cleric cantrip (Sacred Flame) deals damage, the
  Bonus Action list offers **Potent Spellcasting: Temporary Hit Points** for
  the Cleric or an ally within 60 feet, once that turn: twice the Wisdom
  modifier. The Cleric is asked whether to keep Temporary Hit Points it
  already has; an ally keeps the larger amount.
- **Level-8 spells** (15): one level-8 slot. Antimagic Field, Earthquake,
  Holy Aura and Sunburst (below). Control Weather is cut.
- Verification: `opengold_cleric_levels_tests` (the campaign's stop at 15,
  features and prepared counts by level, the level-3 and level-4 spells,
  slots and Channel Divinity uses, each spell below, Sear Undead, Blessed
  Healer, Divine Strike once a turn, a campaign round trip, each level-5 spell
  and Divine Intervention, each level-6 spell, Sacred Flame's dice at 4, 5
  and 11, each level-7 and level-8 spell, Resurrection and Regenerate in
  camp, Improved Blessed Strikes' Temporary Hit Points) and
  `opengold_word_of_recall_tests` (with the installed game: the
  refusal without a sanctuary, preparing it at the Temple of Tyr, the trip
  back from the training schools).

<a id="docs-cleric-the-new-level-3-spells"></a>
#### The new level-3 spells

- **Mass Healing Word** (Bonus Action, 60 feet): up to six creatures, chosen
  one click at a time as for Bless, each regain 2d4 + the Wisdom modifier
  (1d4 more for each slot level above 3).
- **Spirit Guardians** (Action, Concentration up to 10 minutes): spirits in a
  15-foot Emanation around the Cleric, drawn on the map. The Cleric's allies
  are unaffected. An enemy's Speed is halved there (its squares count as
  Difficult Terrain for it); each enemy the Cleric can see makes a Wisdom
  save the first time in a turn the Emanation reaches it or it ends its turn
  there, taking 3d8 Radiant damage, half on a success (1d8 more for each slot
  level above 3). An evil Cleric's guardians deal Necrotic damage instead
  (the character profile carries the alignment, recipe `PC44`).
- **Bestow Curse** (Action, touch, Concentration up to 1 minute; none from a
  level-5 slot): the A cycle offers each curse against an adjacent creature,
  which makes a Wisdom save: Disadvantage on one ability's saves (pick the
  ability), Disadvantage on its attacks against the Cleric, a Wisdom save at
  the start of each of its turns or only the Dodge action, or 1d8 more
  Necrotic damage whenever the Cleric damages it with an attack roll or a
  spell. Remove Curse ends it.
- **Animate Dead** (a minute's casting, 10 feet): the A cycle offers it
  against an enemy's corpse, a Small or Medium Humanoid; a higher slot takes
  two more corpses for each level above 3. As with Magic Circle, the casting
  holds Concentration and takes the Cleric's Action on each turn of its
  minute (ten rounds, LEVELS-1); broken off, it fails and keeps its slot.
  Then each corpse rises as a Zombie (SRD stat block, with Undead Fortitude)
  that fights for the party right after the Cleric, under the player's
  control (LEVELS-1). The Zombies fall again when the fight ends (LEVELS-3),
  and count as defeated enemies for experience.
- Combat checkpoints keep each actor's Divine Strike and controlled-creature
  state (`OGCOMBAT 56`, unchanged).

<a id="docs-cleric-the-level-5-spells"></a>
#### The level-5 spells

- **Flame Strike** (Action, 60 feet): aimed like Entangle, a 10-foot-radius
  column; each creature in it makes a Dexterity save against 5d6 Fire and
  5d6 Radiant damage, half on a success, each type resisted on its own (1d6
  of each more for each slot level above 5).
- **Insect Plague** (Action, 300 feet, Concentration up to 10 minutes): a
  20-foot-radius swarm, Difficult Terrain, drawn on the map. Each creature in
  it when it appears, entering it or ending its turn there makes a
  Constitution save, once a turn, against 4d10 Piercing damage, half on a
  success (1d10 more for each slot level above 5). As with the game's other
  areas the caster is spared. Its light obscurement has nothing to act on.
- **Mass Cure Wounds** (Action, 60 feet): aimed at a point, a 30-foot-radius
  Sphere; up to six allies in it regain 5d8 + the Wisdom modifier (1d8 more
  for each slot level above 5). Adaptation: the six are picked for the
  player, the most hurt allies first, as the caster's choice of creatures in
  the Sphere would be.
- **Greater Restoration** (Action, touch): the A cycle offers what afflicts an
  ally: **Charmed** (also ends a domination), **curse** (Bestow Curse,
  Hex), **Hit Point maximum** (Harm, a Wight's Life Drain), **Petrified** or
  **Befuddlement**. Exhaustion and ability score reductions have nothing to
  act on yet.
- **Contagion** (Action, touch): one entry per ability; a creature that fails
  a Constitution save takes 11d8 Necrotic damage and is Poisoned, with
  Disadvantage on that ability's saves. It saves again at the end of each of
  its turns: three successes end it, three failures make it last seven days.
  Lesser Restoration ends its Poisoned only if the creature succeeds on a
  Constitution save.
- **Dispel Evil and Good** (Action, Concentration up to 1 minute):
  Celestials, Elementals, Fey, Fiends and Undead attack the Cleric with
  Disadvantage. A Magic action ends it early with **Break Enchantment** (an
  ally within 5 feet is freed from such creatures' charm or fear) or
  **Dismissal** (such a creature within 5 feet makes a Charisma save or is
  sent home, counting as defeated, as a banished one is).
- **Raise Dead** (an hour's casting, in camp): from the Camp dialog's Cast /
  Use list, on a member dead up to ten days, for an offering of 300 gp times
  its level (LEVELS-1). It returns with 1 Hit Point and a −4 penalty to
  attack rolls, saving throws and Initiative that lessens by 1 with each Long
  Rest.

<a id="docs-cleric-the-level-6-spells"></a>
#### The level-6 spells

- **Blade Barrier** (Action, 90 feet, Concentration up to 10 minutes): a wall
  of blades 100 feet long, horizontal, vertical or along either diagonal, or
  a ring 60 feet across (LEVELS-3), Difficult Terrain, drawn as a wall. Each
  creature in it when it rises, entering it or ending its turn there makes a
  Dexterity save, once a turn, against 6d10 Force damage, half on a success.
  Its cover has nothing to act on (COVER-1).
- **Create Undead** (a minute's casting, 10 feet): as Animate Dead, chosen
  one corpse at a time: up to three corpses rise as Ghouls (four from a
  level-7 slot, five from a level-8 one), at any hour (LEVELS-3). The Ghoul is
  the SRD stat block: two Bites, each 1d6 + 2 Piercing and 1d6 Necrotic, or
  its Claw at a creature it can paralyze. Ghasts have no stat block in the
  game yet; Create Undead does not raise Wights.
- **Harm** (Action, 60 feet): a Constitution save against 14d6 Necrotic
  damage; on a failure the Hit Point maximum drops by the damage taken, never
  below 1, until Greater Restoration ends it ("Greater Restoration: Hit Point
  maximum"). Aura of Life prevents the drop.
- **Heal** (Action, 60 feet): 70 Hit Points (10 more for each slot level
  above 6) and the end of Blinded and Poisoned.
- **Heroes' Feast** (camp, the whole party): each member gains for a day
  Poison Resistance, Immunity to Frightened and Poisoned, and 2d10 more Hit
  Points at most, healed at once. Its bowl is free (LEVELS-3).
- **Sunbeam** (Action, Concentration up to 1 minute): a 5-foot-wide, 60-foot
  Line; each creature in it makes a Constitution save against 6d8 Radiant
  damage and is Blinded until the Cleric's next turn on a failure, half and
  not Blinded on a success. While it lasts, **Sunbeam: a new Line** (a Magic
  action, no slot) fires another. Its sunlight has nothing to act on yet.
- **True Seeing** (Action, touch, 1 hour): the creature sees Invisible and
  hidden creatures and through magical Darkness, and its attacks ignore Blur.
- **Word of Recall** (camp): cast from the Camp dialog's Cast / Use list. On
  the square where the party just used the Temple of Tyr (or another temple
  of New Phlan) it prepares the party's sanctuary. In other campaigns the
  party can prepare a sanctuary when the temple's script identifies a single
  return map. Casting elsewhere brings the party back to that square using
  the destination's own script and disk. Without a prepared sanctuary it is refused
  and spends nothing. The sanctuary is kept in campaign saves (format 30).

<a id="docs-cleric-the-level-7-spells"></a>
#### The level-7 spells

- **Conjure Celestial** (Action, 90 feet, Concentration up to 10 minutes): a
  pillar of light 10 feet in radius, drawn as moonlight. The light falls on
  each creature the Cleric can see in it when it appears, when the pillar
  moves onto it, when it enters, and when it ends its turn there, once a
  turn: the Cleric's allies regain 4d12 + the Wisdom modifier (Disciple of
  Life adds its 2 + the slot level), the others make a Dexterity save against
  6d12 Radiant damage, half on a success; 1d12 more of each for each slot
  level above 7. The SRD lets the caster choose the light for each creature;
  the game heals allies and sears the rest. Once the Cleric has moved on its
  turn, **Move the pillar of light** moves it up to 30 feet, onto a creature
  the Cleric can see.
- **Divine Word** (Bonus Action, 30 feet): each foe in range makes a Charisma
  save. On a failure, by its current Hit Points: 20 or fewer, it dies; 21–30,
  Blinded and Stunned for an hour; 31–40, Blinded for 10 minutes; 41–50,
  Deafened, which is not modeled (DEAF-1). A Celestial, an Elemental, a Fey or
  a Fiend that fails is sent back to its plane and counts as defeated, as
  after Banishment (LEVELS-1). The SRD's "creatures of your choice" are the
  Cleric's foes.
- **Fire Storm** (Action, 150 feet): up to ten 10-foot cubes, each touching
  another, placed one at a time (LEVELS-3). The board splits into cubes two
  squares by two; aiming starts with one cube on the nearest foe. A click on
  a free cube that touches a placed one adds it; a click on the cube placed
  last removes it, and a click on another placed cube selects it; while only
  one cube is placed, a click anywhere moves it. The arrow keys step a whole
  cube. Each creature in the storm makes a Dexterity save against 7d10 Fire
  damage, half on a success. Flammable objects have nothing to burn.
- **Regenerate** (a minute's casting, touch): in a fight the casting takes
  Concentration and the Cleric's Action on each of its turns for 10 rounds,
  as Animate Dead's does; broken, it fails and keeps its slot. Then the
  creature regains 4d8 + 15 Hit Points (Disciple of Life adds its share) and,
  for an hour, 1 Hit Point at the start of each of its turns ("Regenerate"
  in its conditions). In camp, the hour of regaining 1 Hit Point a turn heals
  the member fully. Severed limbs have nothing to regrow.
- **Resurrection** (camp, an hour's casting): any dead member, however long
  dead, returns with all its Hit Points and the −4 penalty Raise Dead gives,
  which lessens by 1 with each Long Rest. It takes Raise Dead's offering, 300
  gp × the member's level, and can revive a creature turned to dust
  (LEVELS-3). The SRD's century and old-age limits never arise.

<a id="docs-cleric-the-level-8-spells"></a>
#### The level-8 spells

- **Antimagic Field** (Action, Concentration up to 1 hour): a 10-foot
  Emanation around the Cleric, drawn as a ward. No one in it casts a spell,
  the Cleric included; no spell is cast on a creature in it; spell areas and
  lasting spell zones (Spirit Guardians, Insect Plague, a Moonbeam and the
  like) do not affect a creature in it. A creature's spell effects (Bless,
  Hold Person, True Seeing and every other effect Dispel Magic could end) are
  suppressed while it stands in the field: they do nothing, their time still
  runs, and they return when it leaves or the field ends. No Magic action or
  other magic is used in it or on a creature in it either (LEVELS-4): Channel
  Divinity, a spell's later actions (a Sunbeam's new Line, moving a Moonbeam),
  Lay On Hands, Wild Shape, Breath Weapon and smites. Magic items, which do
  not work there either, and teleportation have nothing to act on yet.
- **Earthquake** (Action, 500 feet, Concentration up to 1 minute): a tremor
  100 feet in radius, Difficult Terrain. When it is cast and at the end of
  each of the Cleric's turns, every creature in it makes a Dexterity save; on
  a failure it falls Prone and loses Concentration, the Cleric too.
  Fissures and collapsing structures are left out: the battlefield has no
  depth or buildings with Hit Points.
- **Holy Aura** (Action, Concentration up to 1 minute): a 30-foot Emanation
  around the Cleric, drawn as a ward. The Cleric's allies in it (the SRD's
  "creatures of your choice") have Advantage on every saving throw, and
  attack rolls against them have Disadvantage. A Fiend or an Undead that hits
  one of them with a melee attack makes a Constitution save or is Blinded
  until the end of its next turn.
- **Sunburst** (Action, 150 feet): a 60-foot-radius Sphere; each creature in
  it makes a Constitution save against 12d6 Radiant damage and is Blinded for
  a minute on a failure, saving again at the end of each of its turns; half
  and not Blinded on a success. It ends spell Darkness in the Sphere. Allies
  in the Sphere are not spared.

<a id="docs-cleric-channel-divinity"></a>
### Channel Divinity

- Two uses from level two; a Short Rest restores one, a Long Rest all
  ("Channel Divinity" in the rest and combat resources).
- **Divine Spark** (Action, another creature the Cleric can see within 30
  feet): roll 1d8 + Wisdom modifier. An ally regains that many Hit Points; an
  enemy makes a Constitution save and takes that much Radiant damage, half on a
  success. The SRD lets the Cleric choose Necrotic instead; the game always
  deals Radiant
  ([SPARK-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-spark-1-2026-10-14-divine-spark-always-radiant)).
- **Turn Undead** (Action, offered when an Undead enemy is within 30 feet): each
  Undead enemy within 30 feet makes a Wisdom save or is turned for 1 minute:
  Frightened and Incapacitated, it can only move as far from the Cleric as it
  can, takes no Action or Reaction, and the effect ends when it takes damage or
  the Cleric is Incapacitated (Paralyzed, Sleep, Hideous Laughter or 0 Hit
  Points).
- In the game: A cycles to **Divine Spark** (click the creature) or **Turn
  Undead** (Space). The party AI uses Divine Spark on an ally below half Hit
  Points before spending a spell slot, and Turn Undead whenever it is offered.

Verification: `opengold_cleric_channel_tests` (no Channel Divinity at level one,
two uses, healing, harming with a save, Turn Undead needing an Undead, a turned
zombie fleeing then ending its turn, a checkpoint, damage ending it, uses spent
in fights kept by a campaign save, one back on a Short Rest and all on a Long
Rest) and
`opengold_godot_divine_spark` (A cycle and click, English and Spanish).

<a id="docs-cleric-life-domain-level-3"></a>
### Life Domain (level 3)

- The Life Domain is the SRD's only Cleric subclass, taken automatically at
  level three.
- **Disciple of Life**: a healing spell cast with a slot restores 2 + the
  slot's level more, in combat and in camp.
- **Preserve Life** (Channel Divinity, Action; offered when a Bloodied ally,
  the Cleric included, is within 30 feet): restores five times the Cleric level,
  divided among Bloodied allies within 30 feet, none above half its Hit Point
  maximum. Adaptation: the division is automatic, the most hurt first. Undead
  and Constructs are not healed. The AI uses it whenever it is offered.
- **Life Domain spells**: Aid, Bless, Cure Wounds and Lesser Restoration are
  always prepared from level three and not counted; earlier preparations of
  them free their places.
- **Lesser Restoration** (level 2, Bonus Action, touch): ends one condition on
  an ally: Blinded (Blindness or Color Spray), Paralyzed (Hold Person) or
  Poisoned. It is offered once for each of these the ally has, as **Lesser
  Restoration: Blinded** and so on; nothing deafens yet. The AI uses it whenever
  it is offered.
- Verification: `opengold_cleric_channel_tests` (the always prepared spells,
  Disciple of Life's +3 from a level-one slot on identical rolls, Preserve
  Life, a Lesser Restoration choice for each condition) and the updated preparation checks in
  `opengold_spell_access_tests` and `opengold_spell_component_tests`.

<a id="docs-cleric-aid"></a>
### Aid

- **Aid** (level 2, Action, 30 feet, 8 hours, no Concentration): up to three
  creatures, chosen as for Bless
  ([CLASS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-2-2026-10-04-choosing-several-targets)),
  raise their Hit Point maximum and current Hit Points by 5. A creature already
  aided gains nothing more. The higher maximum is kept in the character's vital
  state, so it lasts after the fight; when Aid ends, Hit Points above the sheet's
  maximum go with it. Each slot level above 2 adds 5 more ([Spell slots](SPELLCASTING-GUIDE.md#docs-spell-slots)).
- `RulesModule::hit_point_maximum` and `CampaignParty::hit_point_maximum` give
  the raised maximum; the campaign's checks, healing, the temple, the rest
  dialog, the party panel and the combat roster use it.
- **In camp** Aid is in the Camp dialog's Cast / Use list. As Pool of
  Radiance's group spells do, the game picks its targets: the three
  members with the lowest Hit Point maximum not already aided, the caster
  included ([AID-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-aid-1-2026-10-14-aid-in-camp-chooses-its-targets)).
- Verification: `opengold_cleric_channel_tests` (two creatures raised by 5, a
  checkpoint, the campaign maximum and its end after 8 hours) and
  `opengold_camp_action_tests` (the camp targets and a second cast).

<a id="docs-cleric-guiding-bolt-bane-and-spare-the-dying"></a>
### Guiding Bolt, Bane and Spare the Dying

- **Guiding Bolt** (level 1, Action, 120 feet): a spell attack for 4d6 Radiant
  (1d6 more from a level-two slot). On a hit, the next attack roll against the
  target before the end of the Cleric's next turn has Advantage; the mark is
  shown as a condition and spent by that roll. The AI casts it like its other
  damage spells.
- **Bane** (level 1, Action, 30 feet, Concentration up to 1 minute): up to three
  enemies, chosen as for Bless, make a Charisma save; on a failure they subtract
  1d4 from attack rolls and saving throws (shown as a condition). A level-two
  slot adds a creature.
- **Spare the Dying** (cantrip, Action, 15 feet): an ally at 0 Hit Points
  becomes Stable. It is a Cleric and Druid cantrip, so Blessed Warrior and
  Druidic Warrior may learn it too. The AI uses it on a dying ally.
- Cleric cantrip choices now offer Sacred Flame and Spare the Dying.
- Verification: `opengold_cleric_channel_tests` (Guiding Bolt's Advantage and
  its end, Bane's -1d4 on an attack, Spare the Dying and no second offer), the
  updated cantrip and preparation checks.

<a id="docs-cleric-hold-person-and-paralyzed"></a>
### Hold Person and Paralyzed

- **Hold Person** (level 2, Action, 60 feet, Concentration up to 1 minute): a
  Humanoid the Cleric can see makes a Wisdom save or is **Paralyzed**,
  repeating the save at the end of each of its turns. Each slot level above
  2 adds a Humanoid ([Spell slots](SPELLCASTING-GUIDE.md#docs-spell-slots)). The AI casts it on a creature with no
  condition, as it does Blindness.
- **Paralyzed** (shown as a condition): Incapacitated (it can only end its turn
  and takes no Reactions) with Speed 0; it automatically fails Strength and
  Dexterity saves, attacks against it have Advantage, and a hit from within 5
  feet is a critical hit.
- Verification: `opengold_cleric_channel_tests` (Humanoids only, Paralyzed, a
  checkpoint, only ending its turn, the repeated save, a failed Dexterity save).

<a id="docs-cleric-sanctuary-warding-bond-and-protection-from-poison"></a>
### Sanctuary, Warding Bond and Protection from Poison

- **Sanctuary** (level 1, Bonus Action, 30 feet, 1 minute): an enemy that makes
  an attack roll against the warded creature, or harms it with a spell, first
  makes a Wisdom save; on a failure the attack or spell is lost
  ([CLASS-9](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-9-2026-10-05-sanctuary)). Areas are not
  stopped. It ends when the warded creature attacks or casts a spell, Shield,
  Counterspell and Hellish Rebuke included; the same end Invisibility.
- **Warding Bond** (level 2, Action, touch, 1 hour; another creature): +1 AC
  and saves and Resistance to all damage; the Cleric takes the same damage the
  creature takes. It ends when the Cleric drops to 0 Hit Points or is more than
  60 feet away (checked at each turn), or when either is bonded again. Its rings
  are not required ([CLASS-8](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-8-2026-10-05-costly-components-that-are-not-consumed)).
- **Protection from Poison** (level 2, Action, touch, 1 hour): Resistance to
  Poison damage; it also ends the creature's Poisoned condition.
- Effects that grant Resistance join the creature's own damage affinities.
- Verification: `opengold_cleric_channel_tests` (a lost attack after a failed
  Wisdom save, Warding Bond's AC, resisted and shared damage and no bond on the
  caster itself, resisted Poison damage). The generic spell table checks now
  prepare each row explicitly, so every castable row is probed.

<a id="docs-cleric-resistance-and-silence"></a>
### Resistance and Silence

- **Resistance** (cantrip, Action, touch, Concentration up to 1 minute): once
  per turn the creature takes 1d4 less damage of the chosen type, before other
  resistances apply. The A cycle offers it once per type, "Resistance: Fire" and
  so on ([CLASS-7](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-7-2026-10-05-choosing-resistances-damage-type)),
  then click the creature. It is a Cleric and Druid cantrip, so Blessed and
  Druidic Warriors may learn it.
- **Guidance** (cantrip, Action, touch, Concentration up to 1 minute): the
  creature adds 1d4 to ability checks with the chosen skill. The A cycle offers
  "Guidance: Athletics" (escaping Ensnaring Strike, Entangle and Web) and
  "Guidance: Medicine" (stabilizing), then click the creature
  ([GUIDE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-guide-1-2026-10-12-guidance-restored)). The 1d4 is
  rolled with the check and logged. It is a Cleric and Druid cantrip too.
- **Silence** (level 2, Action, 120 feet, Concentration up to 10 minutes),
  aimed like Entangle: a 20-foot-radius sphere, tinted on the map. Creatures
  inside take no Thunder damage. Spells have no components
  ([CLASS-11](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-11-2026-10-06-no-spell-components)), so
  it does not stop spellcasting. Deafened is not modeled
([DEAF-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-deaf-1-2026-10-13-blindnessdeafness-without-deafness)).
- Combat checkpoints become `OGCOMBAT 37` (Resistance's once-per-turn use).
- Verification: `opengold_cleric_channel_tests` (eleven Resistance entries, the
  ward and its 1d4, Silence's sphere and a spell cast inside it), and the
  creation checks with three Cleric cantrips.

<a id="docs-cleric-spiritual-weapon"></a>
### Spiritual Weapon

- **Spiritual Weapon** (level 2, Bonus Action, Concentration up to 1 minute):
  click an enemy within 65 feet; the spectral force appears in the open square
  beside it nearest the Cleric (drawn as a gold disc) and makes a melee spell
  attack for 1d8 + Wisdom modifier Force. On later turns **Spiritual Weapon
  attack** (Bonus Action, no slot) moves the force beside an enemy within 25
  feet of it and attacks again. Adaptation: the force goes to the square beside
  the chosen enemy rather than being placed by hand. The force ends with the
  Cleric's Concentration. Each slot level above 2 adds 1d8 to its first attack
  and its later strikes ([Spell slots](SPELLCASTING-GUIDE.md#docs-spell-slots)).
  The AI strikes whenever the attack is offered.
- Verification: `opengold_cleric_channel_tests` (placement beside the target, a
  checkpoint, the later Bonus Action attack, Concentration ending it).

<a id="docs-cleric-prayer-of-healing"></a>
### Prayer of Healing

- **Prayer of Healing** (level 2, ten minutes): a camp spell, used from the Camp
  dialog's Cast / Use row ([CLASS-3](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-3-2026-10-05-holy-water-and-casting-outside-combat)).
  The five most hurt active members it has not healed since their last Long Rest
  each regain 2d8 (Disciple of Life adds 4). No member is
  chosen in the dialog: the target list is hidden for it, and the result line
  shows the party's total. Adaptation: the members are chosen automatically.
  Each slot level above 2 adds 1d8 ([Spell slots](SPELLCASTING-GUIDE.md#docs-spell-slots)).
- Rules: `RulesModule::use_party_camp_action` handles camp actions that affect
  several members (`CampAction::whole_party`).
- Verification: `opengold_camp_action_tests` (a whole-party action, several
  members healed from one level-two slot, refused again before a Long Rest
  without change, healing again after one).

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/CLERIC.md).

<a id="docs-cunning-action"></a>
## Rogue level two and Cunning Action

Scope: [#218](https://github.com/stdarg/OpenGoldBox/issues/218). SRD 5.2.1,
printed pp. 61–62, gives Rogues Cunning Action at level two: on their turn they
can Dash, Disengage or Hide as a Bonus Action. This increment implemented Dash
and Disengage; [Hide](FEATS-GUIDE.md#docs-hide) followed in
[#219](https://github.com/stdarg/OpenGoldBox/issues/219).
The Rogue attacks batch extends ordinary advancement through level four. #116 later
completed Rogue level four; see [Rogue attacks](FEATS-GUIDE.md#rogue-attacks) and [Rogue](FEATS-GUIDE.md#docs-rogue).

Source: [official SRD 5.2.1](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf).

<a id="docs-cunning-action-player-path-and-rules"></a>
### Player path and rules

Create a Rogue through the existing Training step, or load an existing Rogue.
At 300 XP use the ordinary level-up control. Fixed-average d8 growth adds
5 + Constitution modifier, plus Dwarven Toughness where applicable; wounds,
training, historical Constitution modifiers and resource expenditure survive.
The sourced grant is `feature:cunning_action`, `class:rogue`, acquired level 2.
Rules 0.6.52 extends advancement through level four and retains Cunning Action.

Q24 approved a labeled Cunning Action dropdown and Use Bonus Action button
in a row below the existing combat buttons. The original choices are Dash and Disengage;
standard control styling, labels and keyboard focus are retained. Unavailable
use is disabled, including off-turn, spent Bonus Actions and pending decisions.
The existing A/Space action cycle also exposes the two commands. No combat save
controls are added; player saves stay outside combat
([SAVE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-save-1-2026-10-25-save-wherever-exploration-is-idle)).

The rules module owns eligibility and spending. Both commands preserve the
ordinary Action. Bonus Dash can combine with Action Dash, adds current Speed
and uses the existing reduction-aware Dash count. Bonus Disengage suppresses
opportunity attacks until the turn ends; the next turn clears its protection.
Other Bonus Actions compete for the same budget. There is no rest-use pool.

<a id="docs-cunning-action-persistence-and-verification"></a>
### Persistence and verification

The character profile validates level-two Rogue profiles and grants; campaign
reconstruction replays their ordinary advancement. Cunning encounters use the
internal combat checkpoint to preserve explicit Dash counts along with
Action/Bonus Action budgets, movement, Disengage and pending reactions.

Native checks are in `tests/cunning_checks.h`, executed by
`opengold_training_tests`; normal creation, XP-gated campaign advancement,
source validation, both Dash orders, shared Bonus Action use, Disengage expiry,
reaction/Temporary HP decisions, rest and continuation are covered.
`tests/cunning_action_view_tests.gd` exercises the actual combat row in English
and Spanish at 1120×800 and 1920×1080, including keyboard interaction.

Verification completed: all 41 native/tool tests (full regression plus focused
reruns), all 17 Godot runtime tests and their eight native prerequisites, main
and demo builds, and localization validation (816 messages). English/Spanish
render captures at both sizes were inspected. Archery's existing test was updated
to distinguish newly supported Rogue level two from unsupported later levels.

ROGUE-2 approves the main-game caption Bonus Action and adds Steady Aim from
level three, using the same dropdown/button. ROGUE-DEMO-1 separately approves the demo row below the battlefield and above
Wake/Stabilize; it is implemented and verified with the same three commands.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/CUNNING-ACTION.md).

<a id="docs-druid"></a>
## Druid

Levels 1–15 of the SRD 5.2.1 Druid (pp. 41–46). Wisdom is the spellcasting
ability.

<a id="docs-druid-spellcasting-primal-order-and-the-circle-of-the-land"></a>
### Spellcasting, Primal Order and the Circle of the Land

- Druids prepare spells from the Druid list like Clerics: two cantrips (three
  from level 4) and 4/5/6/7 prepared spells, with full-caster slots, chosen at
  creation and on gaining a level; a Long Rest may change them. The
  implemented Druid spells through level 2 are on the list. A cantrip may be
  replaced on gaining a level ([Replacing choices](FEATS-GUIDE.md#docs-level-swaps)).
- **Primal Order** (level 1), chosen with the Training controls:
  **Magician** learns one more Druid cantrip and adds the Wisdom modifier
  (minimum +1) to Intelligence (Arcana or Nature) checks; **Warden** trains
  Martial weapons and Medium armor.
- **Produce Flame** (cantrip, Bonus Action, 10 minutes): a flame in hand,
  shown as a condition. While it lasts, "Hurl flame" is an Action (a Magic
  action, not a casting) making a ranged spell attack for 1d8 Fire within 60
  feet, 2d8 from level 5 and 3d8 from 11, with Potent Spellcasting's Wisdom
  modifier; the flame stays. Casting it again replaces it.
- **Shillelagh** (cantrip, Bonus Action, 1 minute): offered only while holding
  a Club or Quarterstaff. Melee attacks with it use the spellcasting ability,
  or Strength if that is better, for the attack and damage rolls and a d8. "Melee attack (Force)" deals Force
  damage instead of the weapon's Bludgeoning
  ([CLOSE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-close-1-2026-10-29-the-last-srd-choices)).
- **Barkskin** (level 2, Bonus Action, touch, 1 hour): the creature's AC is 17
  if it was lower.
- **Circle of the Land** (level 3), the SRD's only Druid subclass: the land
  type is a Training choice at level-up. Its Circle Spells are always
  prepared: Arid (Blur, Burning Hands, Fire Bolt), Polar (Fog Cloud, Hold
  Person, Ray of Frost), Temperate (Misty Step, Shocking Grasp, Sleep) or
  Tropical (Acid Splash, Ray of Sickness, Web). After a Long Rest, not a
  Short Rest, the rest window offers the land again (rules 0.6.175); a spell
  the new land makes always prepared leaves the prepared list
  (`opengold_druid_tests`, `land_rest_checks`).
- Druidic and Wild Companion are removed (SRD-DECISIONS). Wild Shape and
  Land's Aid are below.
- Verification: `opengold_druid_tests` (Produce Flame and its hurl,
  Shillelagh's Wisdom attack bonus, Magician's cantrip and Warden's armor,
  the Arid Circle Spells and Fire Bolt, Barkskin's AC, a third cantrip at
  level 4, the level-one counts and refused preparations),
  `opengold_character_tests` (a Druid made through the ordinary creator),
  `opengold_spell_table_tests` (Druid probes).

<a id="docs-druid-flame-blade-moonbeam-spike-growth-and-heat-metal"></a>
### Flame Blade, Moonbeam, Spike Growth and Heat Metal

- **Flame Blade** (level 2, Bonus Action, Concentration): a fiery blade in hand,
  shown as a condition. While it lasts, "Flame Blade attack" is an Action (a
  Magic action) making a melee spell attack for 3d6 + the spellcasting modifier
  Fire against a creature within 5 feet. The free-hand requirement is not
  checked.
- **Moonbeam** (level 2, Concentration): an aimed 5-foot-radius beam within 120
  feet. A creature makes a Constitution save against 2d10 Radiant, half on a
  success, when the beam appears or moves onto it, when it enters the beam and
  when it ends its turn there, at most once a turn. On later turns "Move
  Moonbeam" is a Magic action that moves the beam onto a creature within 60
  feet of it. Shape-shifting is not affected yet.
- **Spike Growth** (level 2, Concentration): an aimed 20-foot-radius Sphere
  within 150 feet becomes Difficult Terrain; a creature takes 2d4 Piercing for
  each square it moves into or within it on its own move. Forced movement and
  the camouflage's Perception check are not modeled.
- **Heat Metal** (level 2, Druid and Bard, Concentration): offered only against
  a creature wearing metal armor (Medium or Heavy armor other than Hide), as
  the user decided on 2026-10-06. Player characters are judged from their
  equipment, monsters from their `equipment` rows in combat.rules
  ([creature equipment](RECOVERY-GUIDE.md#docs-creature-equipment)): the Slums goblin and orc
  leaders wear metal. The armor deals 2d8 Fire; a failed Constitution save gives
  Disadvantage on attack rolls until the start of the caster's next turn (worn
  armor cannot be dropped). "Heat Metal again" repeats it as a Bonus Action on
  the caster's later turns within 60 feet. Ability checks are not affected.
- Verification: `opengold_druid_tests` (the blade's Bonus Action and attack,
  the beam's saves on appearing, entering, ending a turn and moving, Difficult
  Terrain and spike damage, Heat Metal on a character in Chain Mail but not on
  a monster, and its later Bonus Action).

<a id="docs-druid-wild-shape-and-lands-aid"></a>
### Wild Shape and Land's Aid

- **Wild Shape** (level 2): two uses, one back on a Short Rest and all on a
  Long Rest, kept in the store Channel Divinity and Rage use. The Bonus Action
  dropdown offers "Wild Shape: Wolf", "...: Boar", "...: Giant Lizard" and
  "...: Giant Snake", and "Leave Wild Shape" while in a form (CLASS-10: the
  Beasts with game art that the SRD allows at levels 2-4; every Druid knows
  all four).
- In a form the Druid keeps its Hit Points, mental scores, proficiencies and
  features and gains Temporary Hit Points equal to its Druid level. The
  Beast's AC, Speed, size, Strength, Dexterity, physical saves and attack
  replace the Druid's; equipment merges into the form (so Heat Metal finds no
  armor); no spells are cast, but Concentration continues. Taking or leaving a
  form mid-turn changes the movement left by the difference in Speed; movement
  already spent stays spent.
  - Wolf: AC 12, Speed 40, Bite +4 for 1d6 + 2 Piercing; Pack Tactics, and a
    hit knocks a Medium or smaller creature Prone.
  - Boar: AC 11, Speed 40, Gore +3 for 1d6 + 1 Piercing; Bloodied Fury
    (Advantage at half its Hit Points or fewer). Charge (rules 0.6.171): a
    Gore hit right after moving 20 feet or more in a straight line, each step
    5 feet closer to a Medium or smaller target, deals 1d6 more Piercing
    damage and knocks the target Prone. Any command between the run and the
    Gore, other than moving, ends the run; combat checkpoints keep it
    (`OGCOMBAT 51`).
  - Giant Lizard (Large): AC 12, Speed 40, Bite +4 for 1d8 + 2 Piercing.
  - Giant Snake (the SRD Constrictor Snake, Large): AC 13, Speed 30, Bite +4
    for 1d8 + 2 Piercing. Constrict is not offered: grappling is not planned
    (SCOPE-2), and its Swim Speed goes unused.
  - Every form's original art is wide, so the form fills two squares side by
    side, its top-left one the Druid's square
    ([FOOT-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-foot-1-2026-10-26-creatures-fill-the-squares-their-art-fills));
    without room there, the Druid takes the nearest space with room. A move
    puts the form's left square on the square chosen.
  - A form wears the Combat Sprite Catalog's new art of the creature drawn
    with its original icon (the wolf's, the wild boar's), as that creature
    stands on the battlefield; without it, the original icon
    ([#274](https://github.com/stdarg/OpenGoldBox/issues/274)). Summoned
    creatures and Animate Objects' objects do the same.
- The form ends on "Leave Wild Shape", another Wild Shape, 0 Hit Points, being
  Incapacitated at the start of the Druid's turn, fleeing the battlefield, or
  when the fight ends
  ([WILD-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-wild-1-2026-10-13-wild-shape-lasts-until-the-fight-ends),
  a departure from the SRD's hours; rules 0.6.168).
- The combat view draws the Druid as the Beast's original combat icon (the
  art research's candidates: Wolf CPIC4 106, Wild Boar CPIC6 120, Giant
  Lizard CPIC8 59, Giant Snake CPIC5 60).
- **Land's Aid** (Circle of the Land, level 3): a Magic action spending a use
  of Wild Shape, aimed at a point within 60 feet. Each enemy in the 10-foot
  Sphere makes a Constitution save against the spell save DC, taking 2d6
  Necrotic, half on a success; the most wounded ally in it regains 2d6 Hit
  Points. The enemies and the ally are chosen automatically.
- Verification: `opengold_druid_tests` (each form's AC, Speed and attack bonus
  with the Druid's Hit Points kept, the Wolf's Temporary HP, no spells, a
  checkpoint, the bite and its Prone, Concentration on Faerie Fire continuing,
  Heat Metal finding no armor on a shaped Druid, leaving the form; the form
  ending at 0 Hit Points, on a turn begun Incapacitated and when it lapses; and
  Land's Aid's thorns, healing and spent use). A form carried into a new fight
  applies from its start (rules 0.6.167; it used to wait for the Druid's turn).

<a id="docs-druid-levels-515"></a>
### Levels 5–15

The Druid advances to level 15, the cap ([LEVELS-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-1-2026-10-14-levels-510),
[LEVELS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-2-2026-10-15-level-cap-15)).

- **Spellcasting** (SRD 5.2.1 p. 41): a full caster's slots; prepared spells
  9, 10, 11, 12, 14 and 15 at levels 5–10; a fourth cantrip at 10. The kept
  Druid spells open with their slots: at 5 Call Lightning, Conjure Animals,
  Dispel Magic, Plant Growth, Protection from Energy, Revivify, Sleet Storm and
  Wind Wall; at 7 Blight, Charm Monster, Confusion, Conjure Minor Elementals,
  Conjure Woodland Beings, Dominate Beast, Fire Shield, Freedom of Movement,
  Giant Insect, Ice Storm, Polymorph, Stoneskin and Wall of Fire; at 9
  Antilife Shell, Cone of Cold, Conjure Elemental, Contagion, Greater
  Restoration, Insect Plague, Mass Cure Wounds, Reincarnate and Wall of
  Stone; the cut spells stay cut.
- **Circle Spells:** arid Fireball (5), Blight (7), Wall of Stone (9); polar
  Sleet Storm, Ice Storm, Cone of Cold; temperate Lightning Bolt, Freedom of
  Movement (Tree Stride is cut); tropical Stinking Cloud, Polymorph, Insect
  Plague, always prepared.
- **Call Lightning** (Action, Concentration up to 10 minutes): a storm cloud
  forms over the Druid; a bolt strikes a point within 60 feet of the square
  under the cloud's centre: each creature within 5 feet of it makes a
  Dexterity save against 3d10 Lightning (1d10 more per slot level above 3),
  half on a success. **Call Lightning: another bolt** (a Magic action) calls
  one more under the cloud, wherever the Druid has gone. There is no weather,
  so the storm's extra 1d10 is never gained.
- **Giant Insect** (Action, Concentration up to 10 minutes): one entry each
  for a centipede, a spider and a wasp. It joins the fight right after the
  Druid, played by the player (LEVELS-4), drawn as the game's Large
  Scorpion: AC 11 + the slot level, 30 Hit Points and 10 more per slot level
  above 4, half the slot level in Poison Jabs (reach 10 feet, the Druid's
  spell attack, 1d6 + 3 + the slot level Piercing and 1d4 Poison); the spider
  also has Web Bolt (60 feet, 1d10 + 3 + the slot level Bludgeoning). The Web
  Bolt's Speed 0, the centipede's Venomous Spew and the wasp's flight are
  left out. It vanishes at 0 Hit Points or with the spell.
- **Antilife Shell** (Action, Concentration up to 1 hour): a 10-foot
  Emanation around the Druid. No creature but the Druid, a Construct or an
  Undead walks across its edge, in or out, and no such creature's melee
  attack reaches across it; spells and ranged attacks pass. If the Druid
  moves so that a creature passes through it, the spell ends.
- **Wild Resurgence** (5): with no Wild Shape use left, **Wild Resurgence: a
  level-N slot for Wild Shape**, no action, once a turn, trades a slot for a
  use; once per Long Rest, **Wild Resurgence: Wild Shape for a level-1 slot**
  trades a use for a spent level-1 slot.
- **Natural Recovery** (Land 6): once per Long Rest, any levelled Circle
  Spell is also offered as "<spell> (Natural Recovery)", cast without a slot;
  after a Short Rest, the rest's recovery choices recover spent slots of
  levels 1–5 adding up to half the Druid level, rounded up, as Arcane Recovery
  does for a Wizard.
- **Wild Shape** has three uses from 6, and from 8 the **Tiger** (CR 1; the
  game's Tiger art): AC 13, 30 Hit Points, Speed 40, Rend +5 for 2d6 + 3
  Slashing, knocking a Large or smaller creature Prone. Its Nimble Escape is
  left out; no other CR 1 Beast has art.
- **Elemental Fury** (7): a level-up choice. **Potent Spellcasting** adds the
  Wisdom modifier to a Druid cantrip's damage; **Primal Strike**: once on each
  of the Druid's turns, right after a weapon or Beast form hit, **Primal Strike
  (Cold)**, **(Fire)**, **(Lightning)** or **(Thunder)** adds 1d8 of it,
  doubled on a critical hit.
- **Ability Score Improvement** (8).
- **Nature's Ward** (Land 10): the Druid cannot be Poisoned (any Poisoned
  effect falls away at once), and resists its land's element: Fire (arid),
  Cold (polar), Lightning (temperate) or Poison (tropical).
- **Land's Aid** deals and heals 3d6 from 10.
- **Level-6 to level-8 spells:** at 11 Conjure Fey, Flesh to Stone, Heal,
  Heroes' Feast, Sunbeam and Wall of Thorns; at 13 Fire Storm, Regenerate and
  Reverse Gravity; at 15 Befuddlement, Earthquake, Incendiary Cloud,
  Sunburst and Tsunami (the shared ones work as for the
  [Cleric](FEATS-GUIDE.md#docs-cleric-levels-515) and the [Wizard](FEATS-GUIDE.md#docs-wizard-levels-515)).
- **Animal Shapes** (Action, 30 feet): one entry per Beast form (Wolf, Boar,
  Giant Lizard, Giant Snake, Tiger), then the willing creatures are chosen,
  the Druid among them if it likes. Each takes the form, keeping its own Hit
  Points, with Temporary Hit Points equal to the form's, and casts no spells.
  It lasts the fight (LEVELS-3); **Leave the animal shape** (a Bonus Action)
  ends it sooner, and the Temporary Hit Points go with it. Changing forms with a
  later Magic action is not offered; the Giant Scorpion, the one CR 2–4 Beast
  with art, is left out, its claws and poison sting not modelled.
- **Conjure Fey** (Action, Concentration up to 10 minutes): a fey spirit
  appears beside a creature and makes a melee spell attack for 3d12 + the
  Wisdom modifier Psychic (1d12 more per slot level above 6); a hit leaves the
  creature Frightened of the Druid until the start of the Druid's next turn.
  On later turns **Fey spirit attack** (a Bonus Action) teleports it up to 30
  feet and attacks again. It is drawn as Spiritual Weapon's force is.
- **Wall of Thorns** (Action, Concentration up to 10 minutes): a wall 60 feet
  long in any of four directions or a ring 20 feet across (LEVELS-3); it hides
  what is in it, its squares cost 4 feet of movement a foot, and as it rises
  each creature in it makes a Dexterity save against 7d8 Piercing, half on a
  success. Entering a square of it or ending a turn in it is a Dexterity save
  against 7d8 Slashing, once a turn (1d8 more of each per slot level above 6).
- **Reincarnate** (camp, an hour's casting): from the Camp dialog's Cast /
  Use list, on a member dead up to ten days, for Raise Dead's offering of
  300 gp times its level (LEVELS-5). A d10 names the new body's species (a 1
  rolls again: Dragonborn, Dwarf, Elf, Gnome, Goliath, Halfling, Human, Orc
  or Tiefling). The creation pages open for it: the race page, with only that
  species, the name and the gender fixed, for the species' choices; a
  Human's Versatile Magic Initiate spells, when chosen; the combat icon; the
  portrait, starting on a face of the new species; then the sheet, whose
  **Reincarnate** casts the spell. **Cancel** goes back to town with nothing
  spent; the dice are only read until the spell is cast, so casting again
  forms the same species. The member returns with all its Hit Points and no
  penalty; class, level, scores, background, skills and items stay, and its
  levels are made again on the new body. A skill or cantrip it already has
  is not offered among the species' choices, and a skill of the old species
  that it built Expertise on stays ("Kept from the former body").
- **Tsunami** (Action, Concentration up to 6 rounds): a wall of water across
  the field in any of four directions, 10 feet thick (LEVELS-5: the SRD's
  minute of casting and 50 feet would not fit a fight or a battle map); its
  second row lies on the side away from the Druid. As it rises each creature
  in it makes a Strength save against 6d10 Bludgeoning, half on a success. At
  the start of each of the Druid's later turns it moves 50 feet away from
  the Druid, carrying the creatures in it or in its way, each of which makes
  a Strength save or takes 5d10 Bludgeoning; each move deals 1d10 less, and
  after the 1d10 move it subsides at the end of the turn. Carried into an
  obstacle, a creature takes the push damage of PUSH-1; the field's edge
  stops it without harm, and a wave that leaves the field ends. A creature
  in the water moves only after a Strength (Athletics) check against the
  spell's DC, once a turn; a failure holds it for the turn.
- **Ability Score Improvement** (12).
- **Nature's Sanctuary** (Land 14): **Nature's Sanctuary**, a Magic action
  and a Wild Shape use, raises a 15-foot cube of spectral trees within 120
  feet for a minute: allies among them share the Druid's Nature's Ward
  Resistance; **Move Nature's Sanctuary** (a Bonus Action) moves it up to 60
  feet. Its Half Cover is cut (COVER-1).
- **Land's Aid** deals and heals 4d6 from 14.
- **Improved Elemental Fury** (15): Primal Strike deals 2d8; Potent
  Spellcasting's Druid cantrips with a range of 10 feet or more reach 300 feet
  farther, across any battle map (#185).
- Verification: `opengold_druid_levels_tests` (the campaign to 15,
  prepared counts, the features' grants, level 5's description, a level-10
  round trip, Fireball as an arid Circle Spell and Natural Recovery's free
  cast once, Natural Recovery's Short Rest choice, Wild Resurgence's slot,
  Primal Strike, the Tiger from 8, Call Lightning and its second bolt, Giant
  Insect, Antilife Shell keeping a brute out, Conjure Fey's two attacks, Wall
  of Thorns, Nature's Sanctuary and its move, Animal Shapes' Tiger and its
  end).

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DRUID.md).

<a id="docs-fighter-styles"></a>
## Fighter starting Fighting Style

[SRD 5.2.1 pp. 47, 87–88](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf)
gives Fighters one Fighting Style feat at level one. Archery adds +2 to attack
rolls with Ranged weapons; Defense adds +1 AC while wearing armor. Neither feat
is repeatable. Defense is the recommended starting choice in the SRD.

The Training step's Fighting Style radio buttons, each with its benefit beside it, come first and require one of the
currently implemented styles before Next. Keyboard selection retains focus;
Back and background changes preserve the choice. Changing away from Fighter
removes it. Presets receive a pre-generated choice. The shared C++ training
service owns the entitlement and validation; Godot uses its option metadata.

The selected feat records `class:fighter:fighting_style` at level one. It is
separate from the level-four ability improvement/feat entitlement. A Fighter
can acquire both styles from distinct sources, but cannot take the same feat
twice. Choosing a starting style does not prevent a later Constitution increase.
The existing armor and ranged-attack rules apply the effects.

The character profile validates the new source.

Native checks cover prerequisites across all twelve classes, duplicate and
invalid choices, atomic replacement, independent AC/attack expectations,
Constitution history, save round trips and rejection of older version
identities. Godot checks cover keyboard selection, Next,
Back, class changes and English/Spanish layouts at both supported test sizes.

Rules 0.6.53 adds Great Weapon Fighting to these same controls and supports
replacing the class style at gained Fighter levels 2–4. Keep current is the
default. Replacement requires an existing class-granted style.

The [style-route packet](FEATS-GUIDE.md#fighting-style-routes) also covers actual Paladin and
Ranger level-two entitlements and level-four feat selection. #85 is now completed by Two-Weapon Fighting and the
[Weapon Mastery integration](https://github.com/stdarg/OpenGoldBox/blob/ebf180e7d50527e4b993d6fb47306e9775bb4a71/docs/WEAPON-MASTERY.md#optional-hit-mastery-integration).
#140/#147 later completed the Paladin and Ranger style and mastery choices.

Verification: all 41 native/tool checks pass across the regression run and the
focused rerun of six updated training-completion fixtures. All 16 Godot runtime
checks and seven native prerequisites pass, with the two dependent resource UI
checks rerun after their fixtures rebuilt. Main/demo builds and full party flows
pass through creation, shops, combat, level two, recovery and later combat.
Demo creation also passes. Keyboard training checks pass headlessly and with
rendering; English/Spanish layouts were inspected at 1120×800 and 1920×1080.
All 755 localization messages validate. The full-party test's temporary Wizard
fixture clears the Fighter-only choice, preserving the real class restriction.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/FIGHTER-STYLES.md).

<a id="docs-fighter"></a>
## Fighter

The Fighter (Champion) as the game plays it from level 5 to 15, from SRD 5.2.1
pp. 47–49. Levels 1–4 are in [Fighting Styles](FEATS-GUIDE.md#docs-fighter-styles),
[Action Surge](RECOVERY-GUIDE.md#action-surge), [Weapon Mastery](FEATS-GUIDE.md#weapon-mastery) and
[Champion](FEATS-GUIDE.md#champion); the plan is [levels 5–10](PROJECT-REFERENCE.md#levels-5-10), and the
facts for 11–15 are in the [inventory](SRD-CONTENT-REFERENCE.md#levels-11-15-inventory).

A Fighter reaches level 15, the game's cap and the Training Hall's limit for
every class ([LEVELS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-2-2026-10-15-level-cap-15)).

| Level | Gains |
| ---: | --- |
| 5 | Extra Attack, Tactical Shift; Proficiency Bonus +3 |
| 6 | A feat or ability points |
| 7 | Champion: a second Fighting Style feat |
| 8 | A feat or ability points |
| 9 | Indomitable, Tactical Master; Proficiency Bonus +4 |
| 10 | Champion: Heroic Warrior; a fifth Weapon Mastery; a fourth Second Wind |
| 11 | Two Extra Attacks |
| 12 | A feat or ability points |
| 13 | Indomitable's second use, Studied Attacks; Proficiency Bonus +5 |
| 14 | A feat or ability points |
| 15 | Champion: Superior Critical |

- **Extra Attack:** each Attack action makes two attacks, Action Surge's too.
  The second may target another creature, and the Fighter may move between
  them. Taking another action ends the Attack action.
- **Tactical Shift:** after Second Wind, the Fighter may move up to half its
  Speed without provoking Opportunity Attacks, with the same free move as the
  Champion's critical hit; **Finish free move** ends it early.
- **Feats at 6 and 8:** the level-4 page again. Skilled is taken once from a
  feat level, as its skills are recorded as one group.
- **Additional Fighting Style:** a Training page choice of a Fighting Style
  feat the Fighter does not have.
- **Indomitable:** once per Long Rest, a failed saving throw the Fighter could
  still pass is rolled again, adding its Fighter level. It is used without
  asking, after Heroic Inspiration, as
  [HEROIC-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-heroic-1-2026-10-14-heroic-inspiration-without-asking)
  uses Heroic Inspiration. The rest window and combat resources show it.
- **Tactical Master:** the A cycle offers "Melee attack (Push)", "(Sap)" and
  "(Slow)", and the ranged forms, for the masteries the weapon lacks, as the
  pact weapon's damage types are offered.
- **Heroic Warrior:** at the start of each of its turns in a fight, a Champion
  without Heroic Inspiration gains it.
- **Two Extra Attacks:** each Attack action makes three attacks.
- **Studied Attacks:** when the Fighter misses a creature, its next attack
  roll against that creature, until the end of its next turn, has Advantage.
  The creature's conditions show the mark.
- **Superior Critical:** weapon and Unarmed Strike attack rolls of 18–20 are
  Critical Hits.

Verification: `opengold_fighter_levels_tests` (ordinary level-ups to 15 and
the campaign's stop at 15, grants, feats, Second Wind, Indomitable's uses,
masteries, the Proficiency Bonus, save and reload, Extra Attack and Two Extra
Attacks with Action Surge and a checkpoint, Tactical Shift, Tactical Master,
Heroic Warrior, Indomitable, Studied Attacks, Superior Critical).

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/FIGHTER.md).

<a id="docs-great-weapon-fighting"></a>
## Great Weapon Fighting

[SRD 5.2.1 p. 88](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=88)
requires the Fighting Style feature. For an attack with a Melee weapon held in
two hands, the feat permits treating each damage die showing 1 or 2 as 3. The
weapon must have Two-Handed or Versatile. This replaces die values, not rolls;
it is not the older reroll rule. Feats are nonrepeatable unless stated otherwise.

<a id="docs-great-weapon-fighting-delivered-foundation"></a>
### Delivered foundation

The internal [damage roller](../src/OpenGold.Rules.Srd5/src/damage_roll.h) supports
an explicit normal or Great Weapon Fighting die rule. Combat selects its die rule from validated feats, weapon properties and grip.
Normal rolls preserve existing behavior and random continuation. The helper doubles dice for critical hits, adds the flat modifier
once and floors only the final total at zero. Choosing the replacement consumes
exactly the same random draws. It can be used for each damage component of an
eligible attack when additional attack damage is implemented.

[Damage tests](../tests/damage_tests.cpp) use independent face and seeded-sum
expectations, including two successive critical damage rolls, negative modifiers
and fixed damage.

<a id="docs-great-weapon-fighting-playable-routes"></a>
### Playable routes

Rules 0.6.53 adds selection through Fighter starting Training,
Paladin/Ranger level-two advancement, and the independent level-four feat choice.
Fighters can replace their class-granted style when gaining levels 2–4. The
class entitlement and feat entitlement stay distinct and cannot duplicate a feat.

STYLE-1 approves automatically applying the beneficial replacement. Eligible
Melee attacks held in two hands use it for each damage die, including critical
and Savage Attacker rolls. One-handed, Ranged, thrown, spell and unarmed attacks
do not benefit. The Savage Attacker log line shows the resulting totals.
There are no new combat saving controls.

PC44 validates the new grants; internal combat27 retains signed pending damage
and the exact RNG continuation. Campaign19 stores a class style choice separately
from the level-four feat and from locked starting training.

The [delivery packet](FEATS-GUIDE.md#fighting-style-routes) records acceptance and verification;
[coverage](RECOVERY-GUIDE.md#docs-srd-coverage) is the completion record. Full Paladin/Ranger features,
other styles, mastery, level5+ and multiclassing remain outside this increment.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/GREAT-WEAPON-FIGHTING.md).

<a id="docs-heavy-weapons"></a>
## Heavy weapons

[EQ03 / #55](https://github.com/stdarg/OpenGoldBox/issues/55) implements the Heavy
property from [SRD 5.2.1 pp. 89, 91](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf).
A Heavy melee weapon requires Strength 13; a Heavy ranged weapon requires
Dexterity 13. Below that score, attacks with the weapon have Disadvantage.
This does not prevent equipping or attacking. It does not change damage,
initiative, saving throws, movement, spell attacks or fallback unarmed strikes.
Small species do not receive the obsolete 2014 Heavy penalty.

Glaive, Greataxe, Greatsword, Halberd, Lance, Maul, Pike, Heavy Crossbow and
Longbow carry the property. [The complete catalog](FEATS-GUIDE.md#docs-weapon-catalog) added the
four previously missing Heavy weapons in #54. Weapon category selects the required
ability, independently of the ability used to make an attack.

The same attack resolver handles normal and opportunity attacks. Heavy combines
with other Disadvantage sources without additional dice, and Advantage cancels
all Disadvantage sources. Existing Modifiers text names the weapon, required
ability, current score and result in English and Spanish. No controls change.
Equipping another weapon and ability increases recompute the requirement.

The penalty is derived from the existing character recipe, so it adds no saved
mutable state. Player saving follows [SAVE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-save-1-2026-10-25-save-wherever-exploration-is-idle): wherever exploration is idle, never in combat.
Checkpoints are internal tests.

[heavy_weapon_tests.cpp](../tests/heavy_weapon_tests.cpp) covers all twelve
classes and all nine Heavy weapons, scores 12/13, independent seeded
normal/critical/miss damage, Small species, non-Heavy two-handed weapons,
spell/unarmed exceptions, multiple Disadvantage sources, cancellation,
opportunity attacks, stale commands, equipment rejection, level-four ASI and
campaign reconstruction. Below-threshold
creation cases respect the project's existing class-entry house prerequisites.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/HEAVY-WEAPONS.md).

<a id="docs-hide"></a>
## Hide

Scope: [#219](https://github.com/stdarg/OpenGoldBox/issues/219). SRD 5.2.1's Hide
action, the Rogue's Cunning Action Hide and the Search action, with the choices
recorded in [HIDE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-hide-1-2026-10-14-finding-hidden-creatures).

<a id="docs-hide-hiding"></a>
### Hiding

A party character may Hide as an Action, and a Rogue from level 2 as a Bonus
Action (Cunning Action), when no conscious enemy has a clear line of sight to
it: a wall between them, or either square Heavily Obscured (Fog Cloud,
Darkness). The game has no partial cover ([COVER-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-cover-1-2026-10-14-no-half-or-three-quarters-cover)),
so an enemy that can see the square blocks hiding. A Halfling's Naturally
Stealthy also counts a creature at least one size larger, friend or foe, as
blocking the line.

The Dexterity (Stealth) check is against DC 15, with Disadvantage in armor that
hinders Stealth, while Frightened or while Poisoned; Halfling Luck and Bardic Inspiration apply as to other checks.
On a success the creature is **Hidden** and has the Invisible condition: attack
rolls against it have Disadvantage, its own have Advantage, and spells that
need sight cannot target it. Its total is the DC to find it. Monsters do not
hide.

<a id="docs-hide-finding-and-ending"></a>
### Finding and ending

Hiding ends when the creature:

- makes an attack roll (after the roll, which keeps its Advantage);
- casts any spell, including a reaction spell such as Shield (HIDE-1);
- uses a Breath Weapon;
- is found.

An enemy finds a hidden creature in its clear view when its Passive Perception
(10 + Perception) reaches the Stealth total; this is checked after every
command, so walking into view of a watchful enemy ends hiding at once. The
Search action (an Action, offered while an enemy is hidden) rolls Wisdom
(Perception) against each hidden enemy in clear view; a Lore Bard on the
hidden side may lower it with Cutting Words ([Bard](FEATS-GUIDE.md#docs-bard-bardic-inspiration-and-cutting-words)). A character's Perception
and Stealth come from its skills; a monster's Perception is its stat block's
skill (the `perception` rows in `combat.rules`) or else its Wisdom save.

The Rogue's Shop's gear
([SECRET-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-secret-1-2026-10-29-the-rogues-shop-and-its-secret-door)):
Boots or a Cloak of Elvenkind give the Stealth check Advantage. Against a
hidden creature wearing the cloak, Passive Perception counts 5 less, and a
search rolls a second d20, the lower counting against it. A Stone of Good
Luck in the pack adds 1 to Perception, Stealth and Initiative, as to every
ability check.

The AI never targets or approaches a hidden creature; with no other enemy
left, it searches. Hiding does not outlast the fight: the saved character state
after combat drops it.

<a id="docs-hide-controls"></a>
### Controls

The Rogue's Bonus Action dropdown lists Hide after Dash and Disengage; it is
disabled while an enemy can see the Rogue. Any character reaches Hide (and
Search, when offered) with A and uses it with Space. The combatant shows
"Hidden" while it lasts.

<a id="docs-hide-verification"></a>
### Verification

[hide_tests.cpp](../tests/hide_tests.cpp) checks who may hide, the Bonus Action
and Action costs, the shown condition, Passive Perception finding a Rogue that
steps into view (and a dull enemy not finding it), Advantage and the end of
hiding on an attack, the AI searching instead of attacking with both outcomes,
and a cantrip without an attack roll ending hiding. The Godot Cunning Action and
Rogue attack checks cover the dropdown.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/HIDE.md).

<a id="docs-level-swaps"></a>
## Replacing choices on gaining a level

SRD 5.2.1 lets a character change some earlier choices when it gains a level.
The level-up window offers them on a **Replace** page, after any checkbox page
(Skilled, Metamagic, invocations) and before the spell page (rules 0.6.176).

| Class | May replace one… | With… |
| --- | --- | --- |
| Bard, Cleric, Druid, Sorcerer, Warlock | cantrip of its class | another cantrip from its class list |
| Paladin (Blessed Warrior), Ranger (Druidic Warrior) | Fighting Style cantrip | another Cleric or Druid cantrip |
| Bard, Sorcerer, Warlock | spell on its list | another class spell of a level it has slots for |
| Warlock | Eldritch Invocation | any invocation it qualifies for at the new level |
| Sorcerer (level 3 onward) | Metamagic option | one it does not know |
| Bard (College of Lore, level 7 onward) | Magical Discoveries spell | another Cleric, Druid or Wizard cantrip or spell of a level it has slots for |

The Cleric, Druid, Paladin, Ranger and Wizard change prepared spells on a Long
Rest instead; the Wizard also swaps a cantrip on a Long Rest.

<a id="docs-level-swaps-in-the-window"></a>
### In the window

Each row is a **Replace** dropdown starting at "Keep current" and a **With**
dropdown, enabled once something is chosen to replace. A row with a Replace
but no With yet holds Next back ("Choose what replaces it, or keep current.").
A row is shown only when there is something to replace and something to
replace it with: a Cleric who already knows every Cleric cantrip the game has
gets no cantrip row. A swapped spell's replacement takes its locked place on
the spell page; if the replacement had been one of the level's new picks, that
place is free to choose again.

<a id="docs-level-swaps-rules-notes"></a>
### Rules notes

- A replacement keeps the replaced cantrip's place: same source and
  acquisition level.
- A replaced invocation records the level it was taken at, so the Warlock's
  level-1 invocation can become one that needs level 2 (the user chose the SRD
  rule over a simpler slot rule, 2026-10-14). Taking Pact of the Tome or a
  Lessons of the First Ones Magic Initiate this way asks for its spells on the
  spell page; replacing one drops the spells it brought.
- Agonizing Blast, Eldritch Spear and Repelling Blast need Eldritch Blast, so a
  level-up that swaps Eldritch Blast away while keeping one of them is refused
  with that reason.
- An invocation cannot be both swapped in and picked as one of the level's new
  invocations; the Replace list leaves out the ones picked.
- Saves record each swap in the level's advancement (campaign format 29; the
  Magical Discoveries swap since format 41).

<a id="docs-level-swaps-verification"></a>
### Verification

`opengold_level_swap_tests` (each class's offers, each swap's effect, a
refused swap, Pact of the Tome in and out, a Bard's cantrip and spell, Blessed
and Druidic Warrior cantrips, save replay) and
`opengold_godot_level_up_lab` (a Sorcerer's cantrip swap through the window,
seen again in the next level's list). `opengold_bard_levels_tests` covers the
Magical Discoveries swap: none before level 6, a level-4 spell offered at 7 but
not a level-5 one, a refused swap and save replay; with original files it writes
the fixture `opengold_godot_creation_discovery_swap` loads to make the swap
through the window in English and Spanish and find it on the next level's page.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/LEVEL-SWAPS.md).

<a id="docs-magic-initiate"></a>
## Magic Initiate

[FT02 / #75](https://github.com/stdarg/OpenGoldBox/issues/75) delivers the Origin
feat, and with it the first source-specific free cast
([#200](https://github.com/stdarg/OpenGoldBox/issues/200)). Authority:
[SRD 5.2.1 p. 87](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=87).

<a id="docs-magic-initiate-the-feat"></a>
### The feat

The character chooses the Cleric, Druid or Wizard spell list, then:

- **Two cantrips** from that list, or as many as are left when the character
  already knows the rest of the list's cantrips in the game
  ([INITIATE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-initiate-1-2026-10-14-magic-initiate-learns-the-cantrips-left)).
- **One level-one spell** from that list. It is always prepared. It can be cast
  once per Long Rest without a spell slot, and also with any slot the character
  has.
- **A spellcasting ability** for these spells: Intelligence, Wisdom or
  Charisma. It sets their spell attack bonus, save DC and any modifier they add
  (a healing spell's, Shillelagh's or True Strike's).

The feat repeats only with another list. Each list is its own feat id
(`feat:magic_initiate_cleric`, `_druid`, `_wizard`), so the grant ledger
rejects a second feat with the same list.

<a id="docs-magic-initiate-where-it-comes-from"></a>
### Where it comes from

| Route | Feat | Choices made |
| --- | --- | --- |
| Acolyte background | Magic Initiate (Cleric) | Spell Choices step at creation |
| Sage background | Magic Initiate (Wizard) | Spell Choices step at creation |
| Level-four feat | Any list not already held | The level-up dialog's spell page |
| Warlock's Lessons of the First Ones (level 2) | Any list not already held | The level-up dialog's spell page |

A Human can also take it as its Versatile Origin feat
([#71](https://github.com/stdarg/OpenGoldBox/issues/71)), chosen on the race page at creation.

<a id="docs-magic-initiate-choices"></a>
### Choices

Following [CLASS-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-1-2026-10-04-finishing-levels-14-for-all-classes),
the feat uses the existing Spell Choices groups, with no new layout:

- "Magic Initiate (Cleric): spellcasting ability", one of three.
- "Magic Initiate (Cleric) cantrips", two.
- "Magic Initiate (Cleric) level 1 spell", one.

A class without spells of its own (an Acolyte Fighter, a Sage Rogue) now has
a Spell Choices step at creation, and a spell page after choosing the feat at
level four. The class's own spellcasting ability is listed first. Ready-made
characters take the first options, so a Character Pool Acolyte Cleric casts
with Wisdom.

A spell is learned only once. The feat does not offer a spell the character
already knows from its class. Picking the same spell in two groups is
rejected.

<a id="docs-magic-initiate-in-play"></a>
### In play

- **Combat.** The feat's cantrips join the Spell dropdown. Its level-one spell
  is offered from a slot as usual, and once per Long Rest as
  "Guiding Bolt (Magic Initiate)". The free cast spends no slot. It is
  therefore still offered after the turn's one spell slot is spent.
- **Shield.** A Shield taught by the feat is cast as a reaction with the free
  cast first, and from a slot only after the free cast is spent. Only the free
  cast is limited to Shield; a slot could have cast any spell.
- **Camp.** Cure Wounds, Healing Word and Goodberry from the feat are offered
  in the Camp dialog's Cast / Use list with the free cast.
- **Resources.** Each feat's free cast is a pool named for its spell, such as
  "Magic Initiate: Guiding Bolt 1/1". The pool is shown in combat and on the
  rest screen. A Long Rest restores it. A feat gained at a new level arrives
  with its free cast.
- **Character sheet.** The Modifiers text lists each spell the feat teaches,
  with that feat's spell attack bonus.

<a id="docs-magic-initiate-persistence"></a>
### Persistence

Grants record the feat and every choice: the ability as
`spellcasting_ability:<ability>` and each spell as `spell:<id>`. Both are
sourced from the feat id. The level-one spell's access is `always_prepared`
and a cantrip's is `cantrip`. Profiles reject:

- a spell from another list
- a third cantrip or a second level-one spell
- an ability other than the three
- a feat's spells without the feat
- one list taken twice

The unspent free casts are a bit set in the vital state (`SRD13`) and in combat
checkpoints (`OGCOMBAT 77`). Rules 0.6.158.

<a id="docs-magic-initiate-not-offered"></a>
### Not offered

The feat's **Spell Change**, replacing one of its spells on gaining a level, is
not offered. Level-up replaces only a class's own spells, cantrips,
invocations and Metamagic options.

<a id="docs-magic-initiate-verification"></a>
### Verification

`opengold_magic_initiate_tests` covers:

- the offered groups for each background
- grants and their provenance
- the always-prepared spell
- invalid and duplicate picks
- the feat's ability in a spell attack and a save DC
- the free cast in combat, its checkpoint, the next fight and its Long Rest
- a caster's free cast after spending the turn's slot
- Shield as a reaction
- the level-four feat and its repeat rule
- Lessons of the First Ones
- camp healing
- tampered grants

`opengold_character_tests` walks an Acolyte Cleric through creation. The
creation, level-up and rest Godot checks pass with the original game data.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/MAGIC-INITIATE.md).

<a id="docs-magic_items"></a>
## Original magic items

Every magic item Pool of Radiance can give the party, decoded from the user's
original files for issue
[#234](https://github.com/stdarg/OpenGoldBox/issues/234). The game's documents
name only a few of them (the kobolds' bracers, rings of protection, the
graveyard sword, Ohlo's potion), so this list comes from the data itself.

<a id="docs-magic_items-sources"></a>
### Sources

- **Fixed treasure.** `ITEM1.DAX` to `ITEM8.DAX` hold item lists. A TREASURE
  instruction in an area script names a list by number (below 128) from the
  bank with the same digit: `ECL4.DAX` takes lists from `ITEM4.DAX`. See
  [Original quests](CAMPAIGN-GUIDE.md#docs-quests-reward) for TREASURE operands. Lists were matched to
  the instructions shown by `opengold_scripts --inspect`. A few scripts load
  the number from a register or a table, and those were traced by hand.
- **Creature gear.** `MONnITM.DAX` record *r* is what creature `MONnCHA.DAX`
  record *r* carries ([Pool of Radiance creature statistics](PROJECT-REFERENCE.md#docs-creature-catalog)). The party
  gets it as loot after the fight. A creature's areas are the scripts whose
  LOAD MONSTER names its record as a constant.
- **Random treasure.** TREASURE item code 128 + *n* rolls *n* items
  ([Random treasure](FEATS-GUIDE.md#docs-magic_items-random-treasure)).
- **Names.** An item's name is up to three words, each an index into a
  255-word table in `START.EXE` (EXEPACK-compressed; 21-byte Pascal strings,
  word 1 = "Battle Axe"). The words are shown last to first: components
  `(162, 224, 66)` read "Ring Of Protection +1". Before identification a magic
  item shows only its base word ("Ring", "Wand").
- **Spells.** Scroll and wand spell numbers index a second table in
  `START.EXE`, spells 1 to 56: 1 Bless, 3 Cure Light Wounds, 15 Magic Missile,
  47 Fireball, 51 Lightning Bolt, 56 Restoration, and so on.

The shops sell no magic items: none of the shop lists (`ITEM3.DAX` 52 to 55,
`ITEM1.DAX` 53) contains one. OpenGoldBox's Rogue's Shop sells a few, known by
name, and the armory's Leather Armor with +1
([SECRET-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-secret-1-2026-10-29-the-rogues-shop-and-its-secret-door)).

<a id="docs-magic_items-regenerating-the-list"></a>
#### Regenerating the list

`opengold_magic_items GAME_DIR` prints every magic item in the item lists and
creature gear, with each record's type, bonus, curse, charges and spells, and
the scripts that name the list or creature by a constant. Lists it reports as
named by no constant were traced by hand below. `opengold_magic_item_tests`
checks the totals and the key facts on this page when `OPENGOLD_GAME_DIR` is
set.

<a id="docs-magic_items-record-fields-used-here"></a>
#### Record fields used here

Item records are 63 bytes ([Pool of Radiance creature statistics](PROJECT-REFERENCE.md#docs-creature-catalog)).

| Byte | Meaning |
| --- | --- |
| 46 | Item type: an `ITEMS` template index (weapon 1-47, armor 50-58, shield 59, magic-user scroll 61, cleric scroll 62, bracers 77, wands 78-79, ring of protection 93, and others). |
| 47-49 | Name components. |
| 50 | Magic bonus: the +N of weapons, armor, shields and rings. On bracers it is the AC improvement (bracers +6 are "AC 4"). On wands, potions and other items it is not an enchantment. |
| 53 | Name words hidden until the item is identified: bit 4 hides byte 47's word, bit 2 byte 48's, bit 1 byte 49's. Most weapons, shields, rings, potions, wands and scrolls have 6 (only the base word shows: "Long Sword"); body armor has 4 (its "+N" is hidden); the Cursed Necklace has 5 ("Necklace"). Mundane items and a few magic ones (the anti-undead sword, Plate Mail +1, Leather Armor +1, Ring of Protection +1, the Efreeti Bottle, most two-spell clerical scrolls) have 0. |
| 54 | Cursed (1). |
| 60 | Charges or uses: wand charges, potion doses, the necklace's missiles. |
| 61 | Spell or power. 1-56 is a spell from the table above. Higher numbers are powers that only items have (see the tables). |
| 62 | Zero on charged items. With bit 0x80 set, it is an effect the item applies while readied, and byte 61 is the effect's argument (see [Byte 62](FEATS-GUIDE.md#docs-magic_items-byte-62-effects)). |

<a id="docs-magic_items-byte-62-effects"></a>
#### Byte 62 effects

When byte 62 has bit 0x80 set, Pool of Radiance applies an effect while the
item is readied, and byte 61 is the effect's argument. This comes from
[por-go](https://github.com/retro-ware/por-go), a port of the game's code
(`readyItem` and `itemAffect`). Curse of the Azure Bonds reads the byte
differently, so coab is not a guide here.

| Item | Byte 62 | Byte 61 | Effect |
| --- | --- | --- | --- |
| Ring of Fire Resistance | 0x81 | 61 | Grants affect 61, fire resistance. |
| Gauntlets of Ogre Power | 0x83 | 38 | Strength 18/00 if that is higher. |
| Long Sword +2, the knight's tomb | 0x84 | 240 | Lawful Good only; another wielder takes 15 damage and loses it (#267). |
| Long Swords +3, Valjevo Castle | 0x84 | 82 | Lawful Evil only, 5 damage (#267). |
| Cloak of Displacement | 0x85 | 89 | Grants affect 89: the first attack roll against the wearer each fight misses. |
| Two-Handed Sword +1 +3 vs Undead | 0x88 | 3 | +2 to attack and damage rolls against the Undead. |

For 0x84, byte 61's low four bits are the alignment and its high four bits the
damage.

<a id="docs-magic_items-catalog"></a>
### Catalog

"Fixed" means a scripted treasure (the area and what happens there).
"Carried" means a creature that has the item. "Random" means the random
treasure generator can produce it.

<a id="docs-magic_items-weapons"></a>
#### Weapons

| Item | Where |
| --- | --- |
| Long Sword +1 | Fixed: equipment stands in Sokal Keep (with Mace +2, Chain Mail +1, Shield +1); Lizard Man Keep hidden treasure. Carried: Norris the Gray (Kuto's Well); 4th-level fighters (Podol Plaza, New Phlan, Valjevo Castle, Buccaneer Base, Nomad Camp); 6th-level fighters (Stojanow Gate, Valjevo Castle); dwarven fighter (Zhentil Keep Outpost). Random. |
| Long Sword +2 | Fixed: the knight's tomb in Valhingen Graveyard (byte 62 = 0x84, byte 61 = 240). Carried: Hassad (Nomad Camp); the commandant (Zhentil Keep Outpost). Random. |
| Long Sword +2 Flame Tongue | Fixed: at the bottom of a deep well in Valjevo Castle NW, found by diving. |
| Long Sword +3 (two) | Fixed: two crossed swords behind an altar, Valjevo Castle SW (byte 62 = 0x84, byte 61 = 82). |
| Long Sword +4 | Carried: the buccaneer captain (Buccaneer Base). |
| Long Sword +5 | Carried: Tyranthraxus (the original's record misspells him TYRANITHRAXUS, Valjevo Castle). |
| Two-Handed Sword +1 +3 vs Undead | Fixed: City Hall, on accepting the Valhingen Graveyard commission (with eight Restoration scrolls' worth, see [Scrolls](FEATS-GUIDE.md#docs-magic_items-scrolls)). |
| Two-Handed Sword +2 | Fixed: the nomad shaman's reward (Nomad Camp). Carried: 6th-level fighter (New Phlan, Valjevo Castle NE); 8th-level fighter (New Phlan, Valjevo Castle tower); envoys (Valjevo Castle NE, Kobold Caves). |
| Two-Handed Sword +1 | Carried: "Hero" (no area traced). Random. |
| Broad Sword +1 | Carried: orc leader (Slums). Random. |
| Broad Sword -2, cursed | Fixed: the weapon pile in Kovel Mansion, guarded by a gas trap. |
| Short Sword +1 | Fixed: Temple of Bane hidden treasure; Kovel Mansion weapon pile. Carried: "Robber" (no area traced). Random. |
| Short Sword +2 | Fixed: the loot pile in Kovel Mansion. |
| Dagger +1 | Fixed: Temple of Bane; Kovel Mansion weapon pile (two). Random. |
| Dagger +2 | Carried: the nomad shaman; a 6th-level magic-user (no area traced). Random. |
| Mace +1 | Fixed: Temple of Bane. Carried: Mace, the half-orc cleric (Temple of Bane). Random. |
| Mace +2 | Fixed: Sokal Keep equipment stands. Carried: 7th-level cleric (New Phlan). Random. |
| Mace +3 | Carried: 5th-level cleric (Valjevo Castle SW). |
| Hammer +1 | Fixed: Temple of Bane; Kovel Mansion weapon pile; the wrecked smithy in Sokal Keep. Random. |
| Hammer +3 | Fixed: a fully equipped warrior's body in a Valhingen Graveyard crypt. |
| Morning Star +1, Scimitar +1 | Fixed: Temple of Bane; Kovel Mansion weapon pile. Random. |
| Spear +1, Hand Axe +1 | Fixed: Temple of Bane. Random. |
| Flail +1 | Carried: orc leader (Slums). Random. |
| Quarter Staff +1 | Fixed: a compartment under a rug at Kuto's Well. Random. |
| Lucern Hammer +1 | Carried: 7th-level dwarf fighter (no area traced). Random. |
| Javelin of Lightning | Carried: 6th-level fighter (New Phlan, Valjevo Castle NE); the commandant (Zhentil Keep Outpost). One use, power 83. Random (a preset). |
| Short Bow +1 | Fixed: Slums, the valuables cache and the treasure room (two lists). Random. |
| Arrow +1 | Not in the game: there is no ammunition (AMMO-UNLIMITED). |
| Sling of Seeking +2 | Fixed: the warrior's body in the Valhingen Graveyard crypt. |

<a id="docs-magic_items-armor-and-shields"></a>
#### Armor and shields

| Item | Where |
| --- | --- |
| Leather Armor +1 | Carried: goblin leader (Slums); "Robber" (no area traced). Random. |
| Leather Armor +4 | Fixed: Kovel Mansion loot pile. |
| Scale Mail +2 | Carried: Hassad (Nomad Camp). Random. |
| Chain Mail +1 | Fixed: Sokal Keep equipment stands; Kovel Mansion weapon pile. Carried: orc leader (Slums); 4th- and 6th-level fighters in many areas; dwarven fighter (Zhentil Keep Outpost). Random. |
| Banded Mail +1 | Fixed: Kuto's Well rug compartment. Random. |
| Banded Armor +2 | Carried: 7th-level cleric (New Phlan). Random. |
| Plate Mail +1 | Carried: 5th-level cleric (Valjevo Castle SW); "Hero" (no area traced). Random. |
| Plate Mail +2 | Fixed: the knight's tomb in Valhingen Graveyard. Carried: 8th-level fighter (New Phlan, Valjevo Castle tower); the commandant (Zhentil Keep Outpost). Random. |
| Plate Mail +3 | Carried: the buccaneer captain. |
| Shield +1 | Fixed: a chest under the Slums floorboards; Sokal Keep equipment stands; the knight's tomb and the vampire's hoard in Valhingen Graveyard. Carried: Hassad; the commandant. Random. |
| Shield +2 | Fixed: Kovel Mansion weapon pile; Lizard Man Keep hidden treasure. Carried: the buccaneer captain. |

<a id="docs-magic_items-rings-and-worn-items"></a>
#### Rings and worn items

| Item | Where |
| --- | --- |
| Ring of Protection +1 | Fixed: Slums valuables cache. Carried: "Theurgist" (no area traced). Random. |
| Ring of Protection +2 | Carried: 6th-level magic-users (Stojanow Gate, Valhingen Graveyard). Random. |
| Ring of Protection +3 | Carried: Tyranthraxus; 8th-level fighter (New Phlan, Valjevo Castle tower); a 6th-level magic-user (no area traced). |
| Ring of Fire Resistance | Fixed: the knight's tomb in Valhingen Graveyard. Carried: Al-Hyam Dazid (Valjevo Castle SE, Zhentil Keep Outpost); the commandant. |
| Ring of Feather Falling | Fixed: under a trap door in Mace's mansion (Wealthy Area). |
| Bracers AC 6 | Carried: kobold leader (Slums). These are the Cluebook's kobold bracers. Random. |
| Bracers AC 4 | Fixed: Kuto's Well rug compartment. Carried: Yarash (Sorcerer's Island pyramid). Random. |
| Bracers AC 3 | Carried: Al-Hyam Dazid. |
| Bracers AC 2 | Carried: the nomad shaman. Its bonus byte is 6, the same as AC 4 bracers. |
| Cloak of Displacement | Fixed: Mendor's Library, where a reptilian monster wakes. Carried: a 6th-level magic-user (no area traced). Power 89. |
| Gauntlets of Ogre Power | Fixed: the Cadorna family chest (Cadorna Textile House). Carried: Tyranthraxus; dwarven fighter (Zhentil Keep Outpost). Random (a preset). |
| Necklace of Missiles | Carried: 5th-level cleric (Valjevo Castle SW). Six missiles, power 87. |
| Cursed Necklace (-5) | Fixed: the hobgoblin shaman's altar (Cadorna Textile House). |

<a id="docs-magic_items-wands"></a>
#### Wands

| Item | Charges, power | Where |
| --- | --- | --- |
| Wand of Magic Missiles | 20 to 67, power 88 | Fixed: Temple of Bane (20); the vampire's hoard in Valhingen Graveyard (33); the nomad shaman's reward (35). Carried: 3rd-level magic-users (Slums, New Phlan, 67); the nomad shaman (50); 7th-level thief (no area traced, 23). Random. |
| Wand of Lightning Bolt | 3, spell 51 | Fixed: scattered objects in Valhingen Graveyard. |
| Wand of Lightning | 20 to 67, spell 51 | Carried: Al-Hyam Dazid (20); Genheeris (Valjevo Castle tower, 56); a 6th-level magic-user (no area traced, 67). |
| Wand of Paralyzation | 23, power 84 | Carried: Yarash. |

<a id="docs-magic_items-potions-and-other-charged-items"></a>
#### Potions and other charged items

| Item | Uses, power | Where |
| --- | --- | --- |
| Potion of Healing | 1, power 85 | Fixed: Temple of Bane; Mendor's Library; Valhingen Graveyard (scattered objects, vampire's hoard); the hobgoblin shaman's altar. Carried: 7th-level cleric (New Phlan); Yarash. Random (a preset). |
| Potion Extra Healing | 3, spell 3 (Cure Light Wounds) | Fixed: Mace's mansion; a jar under Mendor's Library floorboards (three); the warrior's body in the graveyard crypt. Carried: the commandant. Random (a preset). |
| Potion of Speed | 1, power 80 | Fixed: Temple of Bane; under a loose stone in Valjevo Castle NW. Carried: Yarash. |
| Potion of Giant Strength | 1, power 82 | Fixed: Temple of Bane; Mendor's Library. |
| Dust of Disappearance | 1, power 86 | Fixed: Temple of Bane. |
| Manual of Bodily Health | 1, power 90 | Fixed: a book buried in rubbish in Mendor's Library. |
| Efreeti Bottle | none recorded | Fixed: Kobold Caves. Opening it releases an efreeti who answers only when a vampire is near. |

<a id="docs-magic_items-scrolls"></a>
#### Scrolls

Each scroll holds one to three spells. The party can cast from a scroll of its
own kind of magic, and a magic-user can copy magic-user spells into the
spellbook.

| Where | Scrolls (spells) |
| --- | --- |
| City Hall, graveyard commission | Four cleric scrolls: Restoration, Restoration. |
| Valhingen Graveyard | Sixteen cleric scrolls of Restoration, Restoration: the crypt warrior (1), scattered objects (2), the knight's tomb (4), the vampire's hoard (5), a marble chest (4). The crypt warrior also has a magic-user scroll: Slow, Hold Person, Invisibility 10' Radius. |
| Mendor's Library | Cleric: Restoration, Restoration. |
| Slums, chest under the floor | Magic-user: Magic Missile. |
| Slums, orcs (carried) | Cleric: Cure Light Wounds, Cure Light Wounds. The Cluebook's detect magic hint about the orcs' loot. |
| Mace's mansion, trap door | Cleric: Animate Dead, Cure Blindness. |
| Temple of Bane | Magic-user: Fireball, Ray of Enfeeblement, Stinking Cloud. Cleric: Snake Charm, Silence 15' Radius, Bless. Cleric: Animate Dead, Cause Disease, Prayer. |
| Kovel Mansion, scroll cases | Magic-user: Blink, Burning Hands, Mirror Image. Magic-user: Fireball, Detect Invisibility, Reduce. Magic-user: Blink, Ray of Enfeeblement, Slow. Magic-user: Fireball, Haste, Hold Person. Cleric: Prayer, Remove Curse, Animate Dead. Cleric: Hold Person, Cure Blindness, Bestow Curse. |
| Cadorna Textile House, hobgoblin shaman | Magic-user: Blink, Burning Hands, Mirror Image. Magic-user: Fireball, Detect Invisibility, Reduce. |
| Kobold Caves, the kobolds' hoard | Magic-user: Friends, Invisibility, Protection From Normal Missiles. Magic-user: Charm Person, Protection From Evil, Strength. |
| 6th-level magic-user (carried, no area traced) | Magic-user: Fireball, Blink, Blink. |

<a id="docs-magic_items-treasure-by-area"></a>
### Treasure by area

Fixed treasure, with the list that holds it (`bank:record`).

| Area | Event | List |
| --- | --- | --- |
| Slums | Valuables cache: Short Bow +1, Ring of Protection +1 | 2:40 |
| Slums | Leather bag and the treasure room: Short Bow +1 (the list's Arrow +1 is left out) | 2:41 |
| Slums | Chest under a floorboard: Magic Missile scroll, Shield +1 | 2:42 |
| Mendor's Library | Book in the rubbish: Manual of Bodily Health | 2:1 |
| Mendor's Library | A waking reptilian monster: Restoration scroll, Cloak of Displacement, Potion of Healing, Potion of Giant Strength | 2:3 |
| Mendor's Library | Jar under the floor: three Potions Extra Healing | 2:5 |
| City Hall | Graveyard commission: Two-Handed Sword +1 +3 vs Undead, four Restoration scrolls | 3:51 |
| Kovel Mansion | Scroll cases: six scrolls | 3:25 |
| Kovel Mansion | Weapon pile (gas trap): Broad Sword -2 cursed, Chain Mail +1, Shield +2, Short Sword +1, Scimitar +1, Morning Star +1, Hammer +1, two Daggers +1 | 3:27 |
| Kovel Mansion | Loot pile: Leather Armor +4, Short Sword +2 | 3:56 |
| Wealthy Area, Mace's mansion | Trap door: Ring of Feather Falling, Potion Extra Healing, cleric scroll | 1:6 |
| Temple of Bane | The three hidden treasures: three scrolls (1:8); Dust of Disappearance, Wand of Magic Missiles, Potions of Speed, Healing and Giant Strength (1:9); Short Sword, Spear, Scimitar, Morning Star, Mace, Hammer, Dagger and Hand Axe, each +1 (1:17) | 1:8, 1:9, 1:17 |
| Sokal Keep | Untarnished equipment on stands in a glowing corner: Mace +2, Chain Mail +1, Long Sword +1, Shield +1 | 4:21 |
| Sokal Keep | Wrecked smithy: Hammer +1 | 4:19 |
| Cadorna Textile House | Hobgoblin shaman's altar: two scrolls, Potion of Healing, Cursed Necklace | 4:38 |
| Cadorna Textile House | Cadorna family chest: Gauntlets of Ogre Power | 4:39 |
| Valhingen Graveyard | Crypt warrior: Restoration scroll, Sling of Seeking +2, Hammer +3, Potion Extra Healing, magic-user scroll | 4:26 |
| Valhingen Graveyard | Scattered objects: two Restoration scrolls, Wand of Lightning Bolt, Potion of Healing | 4:28 |
| Valhingen Graveyard | Knight's tomb: four Restoration scrolls, Shield +1, Ring of Fire Resistance, Long Sword +2, Plate Mail +2 | 4:29 |
| Valhingen Graveyard | Vampire's hoard: five Restoration scrolls, Shield +1, Potion of Healing, Wand of Magic Missiles | 4:30 |
| Valhingen Graveyard | Marble chest: four Restoration scrolls | 4:59 |
| Valjevo Castle NW | Loose stone: Potion of Speed | 5:34 |
| Valjevo Castle NW | Bottom of a deep well, found by diving: Long Sword +2 Flame Tongue | 5:36 |
| Valjevo Castle SW | Crossed swords behind the altar: two Long Swords +3 | 5:35 |
| Nomad Camp | The shaman's reward: Wand of Magic Missiles, Two-Handed Sword +2 | 7:37 |
| Kobold Caves | The kobolds' hoard: two scrolls | 8:43 |
| Kobold Caves | Efreeti Bottle | 8:50 |
| Lizard Man Keep | Hidden treasure (from a table at `0xAC51`): Shield +2, Long Sword +1 | 8:31, 8:32 |
| Kuto's Well | Compartment under a rug: Bracers AC 4, Quarter Staff +1, Banded Mail +1 | 8:58 |

Three lists hold magic but were not reached from any script:

- `ITEM3.DAX` 26 is a copy of the crypt warrior's list (4:26).
- `ITEM4.DAX` 51 is a copy of the graveyard commission (3:51).
- The Bivant rescue reward in City Hall also sets item list 51 ("trinkets"),
  so as written it would hand out the commission's sword and scrolls again.
  This has not been checked in play.

<a id="docs-magic_items-random-treasure"></a>
### Random treasure

`src/OpenGold.Core/src/random_treasure.cpp` (see
[Original quests](CAMPAIGN-GUIDE.md#docs-quests-random-items)) can roll:

- +1 or +2 weapons, armor and shields (an arrows roll is rolled again).
- Rings of protection +1 or +2.
- Bracers AC 4 or AC 6.
- Magic-user and cleric scrolls of one to three spells.
- Potions of Healing, Extra Healing or Giant Strength (presets).
- The Wand of Magic Missiles, the Gauntlets of Ogre Power and the Javelin of
  Lightning (presets).

These tables follow coab's reconstruction of Curse of the Azure Bonds, and
Pool of Radiance under its original rules rolls them too. They disagree with
Pool's own program: the presets' effect bytes are Curse's numbers (the Potion
of Extra Healing is `(3, 0x63, 0)` where Pool's is `(3, 3, 0)`), and type 67 is
treated like gauntlets, where Pool's is a cloak.

**Pool of Radiance under the SRD rules rolls Pool's own table** (since
2026-12-23, `PoolTreasure::own`; `eclvm.pas`, EclTreasure, and `money.pas`,
GenerateRandomItem), whose wands and potions work by Pool's numbers. Its
enchantments reach +3 and its bracers AC 2, and it adds the Potion of Speed,
Keoghtum's Ointment, the Necklace of Missiles, the Bag of Holding, the Wands of
Paralyzation and Fireballs, the Cloaks of Displacement and Elvenkind, and the
Rings of Feather Falling, Fire Resistance and Invisibility. A roll for which
the original makes a nameless item gives none. One javelin in five is a Javelin
of Lightning, as in Curse: Pool's own index misses the template it means.

Any random item can come from Ohlo's reward (one item), the Slums treasure
(three), the Sorcerer's Island pyramid (three), the Kobold Caves (two) and the
wilderness lairs.

<a id="docs-magic_items-in-opengoldbox"></a>
### In OpenGoldBox under the SRD rules

This is the conversion of the original records to the SRD module's items
(`equipment_conversion`, `src/OpenGold.Core/src/item_conversion.cpp`). Under the original
rules the items are not converted: each keeps its `ITEMS` record and does what
its game's rules make it do, so Gauntlets of Ogre Power give Strength 18/00,
not 19, in the games whose rules apply their power
([The original rules](CAMPAIGN-GUIDE.md#docs-original-rules), Readied items'
powers).

Issue [#234](https://github.com/stdarg/OpenGoldBox/issues/234) tracks the work;
[MAGIC-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-magic-1-2026-10-17-the-originals-enchanted-weapons-and-armor)
records the decisions.

**Each item converts by its own game's numbers.** Pool of Radiance, Curse and
Gateway share one numbering of item types; Champions, Secret, Death Knights,
Pools of Darkness and Treasures share another, in which 18 is a Long Sword and
36 Plate Mail, not a halberd and a Long Sword. Item powers and spells have the
rules' common numbers (`original::canonical_item_power`,
`original::canonical_spell`), read by each game's own. A party's items have the
numbers of the game it plays (`CampaignParty::game`): the SRD rules take in no
character from another game. The type numbers below are Pool's. Until 2026-12-23
every game's items were read by Pool's numbers; a save from before then loads
with each item as its own game has it
([Save compatibility](CAMPAIGN-GUIDE.md#phlan-equipment-conversion-older-saves)).

- **Enchanted weapons, armor and shields** (#261) convert to an item key that
  carries the enchantment: `longsword+2`, `chain_mail+1`, `shortbow+1`.
  A special weapon adds a power: `longsword+2:flame_tongue`,
  `greatsword+1:undead`, `longsword-2:cursed`. The format is in
  `src/OpenGold.Rules/include/opengold/item_key.h`. The weapon's bonus adds
  to attack and damage rolls; armor's and a shield's add to Armor Class.
  Magic Weapon adds nothing to a weapon that has its own bonus. There is no
  ammunition, so a bow's shot has the bow's bonus.
- **No item needs attunement**
  ([MAGIC-4](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-magic-4-2026-10-20-no-attunement)), and there is
  no limit on how many magic items a character uses.
- **Flame Tongue**: its wielder gets a Bonus Action to light the blade (and
  another to douse it); while it is lit, each hit deals an extra 2d6 Fire
  damage. Every fight starts with the blade unlit, and its light is not
  modeled.
- **The cursed Broad Sword -2** cannot be unequipped, or replaced by another
  weapon, once equipped; in a fight its wielder cannot put it down to draw a
  bow or a Torch. Remove Curse, cast on the wielder in camp or in a fight,
  lets the wielder put the sword down, as in the original, and it is lost: at
  once in camp, or when the fight ends. In that fight the wielder may already
  draw another weapon. Worn or packed, it can be neither sold nor dropped
  ([SELL-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-sell-1-2026-11-05-selling-and-dropping-items)).
- The special weapons are known by their name words in Pool, Curse and Gateway:
  241 Flame Tongue and 253 "+3 vs Undead". Byte 54 marks a cursed item in every
  game.
- **Alignment-bound swords** (#267,
  [MAGIC-7](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-magic-7-2026-10-22-alignment-bound-swords)): byte
  62 = 0x84 binds the sword to the good or evil half of byte 61's alignment
  (`longsword+2:good`, `longsword+3:evil`). A member of another alignment who
  equips it keeps it in the pack and takes byte 61's high four bits as Force
  damage, each time; a member already at 0 Hit Points takes none. Identified,
  its note says whom it serves.
- **Wands, potions and other charged items** (#263,
  [MAGIC-3](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-magic-3-2026-10-19-wands-potions-and-other-charged-items))
  do what their SRD counterparts do and keep the original's charges, which
  never recharge. Each converts by its spell or item power (byte 61): wands to
  a plain wand with a power (`wand:magic_missiles`, `wand:lightning_bolts`,
  `wand:paralysis`), the Javelin of Lightning to `javelin:lightning`, and the
  rest to items of their own. The inventory's quantity counts what is left
  ("23 charges", "6 missiles", or potions; Potion Extra Healing's three doses
  are three Potions of Greater Healing).
  - In a fight, from the Items menu: a potion is drunk, or given to a creature
    within 5 feet, as a Bonus Action; a held wand casts its spell with the
    Magic action at DC 15; a missile of the Necklace of Missiles explodes as an
    8d6 Fireball at DC 15; Dust of Disappearance, thrown with the Utilize
    action, turns its user and allies within 10 feet Invisible for 2d4 minutes;
    a Potion of Speed ends without Haste's lethargy, and neither it nor the dust
    needs Concentration; the Javelin of
    Lightning's bolt (4d6 in a line, DC 13, then 4d6 more on its hit) works once
    until a Long Rest. Potions, missiles and dust are not spells, so
    Counterspell cannot stop them and a raging creature can use them.
  - A Thief's Fast Hands uses a wand, the necklace or dust as a Bonus Action.
  - Outside combat, the inventory's Use drinks a healing potion or a Potion of
    Giant Strength (whose hour carries into the next fight) and reads the
    Manual of Bodily Health: Constitution and its maximum rise by 2, and the Hit
    Point maximum follows as though the new modifier had counted from level 1.
  - Quick characters use their items, whether or not Quick magic is on.
  - An item with no charge or dose left is gone. Nothing needs attunement. The
    Efreeti Bottle stays the original's scripted quest item.
- **Rings, bracers, the cloak, gauntlets and necklaces** (#264,
  [MAGIC-5](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-magic-5-2026-10-20-rings-bracers-and-other-worn-items))
  are worn from the inventory: two rings, three Ioun Stones and one of each
  other kind, needing no hand. The character sheet lists them as "Worn" and adds their saving
  throw change to its saving throws. Each converts by its item type, or by the
  effect byte 62 applies when it is readied: `ring_of_protection+2`,
  `ring_of_fire_resistance`, `ring_of_feather_falling`, `bracers+4` (the
  original's Bracers AC 6), `cloak_of_displacement`, `cloak_of_elvenkind`,
  `gauntlets_of_ogre_power` and `necklace-5:cursed`. A plain ring does nothing.
  - A Ring of Protection adds its bonus to Armor Class and saving throws; only
    the better of two counts.
  - Bracers make Armor Class 10 + their improvement + Dexterity unless the
    armor's is better; a shield still adds.
  - The Cloak of Displacement adds 2 to Armor Class, and the first attack
    roll against its wearer in each fight misses.
  - Gauntlets of Ogre Power make Strength 19. It counts on an Unarmed Strike
    too, as a Potion of Giant Strength's 21 does. A Finesse weapon, in melee or
    thrown, a Monk's attacks and a pact weapon use it when it beats the ability
    they use. The potion's counts as well on the off hand's attack, a thrown
    weapon and an Unarmed Strike made while holding a weapon.
  - The Ring of Fire Resistance stops ordinary fire (a Torch, Alchemist's
    Fire, burning oil) and takes 2 per die from magical fire, at least 1 per
    die; saves against magical fire gain +4.
  - The Ring of Feather Falling does nothing.
  - The Cursed Necklace takes 5 from Armor Class and saves and stays on until
    Remove Curse, after which it is lost.
  - Unidentified, a worn item's note says only that it needs no hand.
  - Monsters keep their authored stat blocks; the worn items they carry come
    to the party as loot. On Hard and above they bring their potions, wands
    and scrolls into the fight and use them, and what they use is gone from
    the loot
    ([DIFF-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-diff-1-2026-10-21-difficulty-and-monsters-that-use-their-items)).
- **The later games' items** (#1085, [MAGIC-8](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-magic-8-2026-12-23-the-later-games-items)):
  the elfin and drow arms, girdles, gauntlets, cloaks, belts, robes, hats, Ioun
  Stones, periapts, rings, boots, wands, rods, protection scrolls and
  dragonlances of the games after Pool of Radiance convert too, such as
  `chain_mail+3:elven`, `pike+5:dragons`, `girdle_of_giant_strength+3`,
  `cloak_of_protection+2` or `wand:ice_storm`. MAGIC-8 lists what each does. A
  save made while one did nothing loads with the item it now is.
- **Scrolls** (#265,
  [MAGIC-6](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-magic-6-2026-10-20-spell-scrolls)) convert with
  the spells their bytes 60-62 name, mapped to SRD 5.2.1 spells or stand-ins:
  `scroll:arcane:fireball,ray_of_enfeeblement,stinking_cloud`,
  `scroll:divine:greater_restoration,greater_restoration`,
  `scroll:arcane:invisibility@3` (Invisibility, 10' Radius). The format is in
  `src/OpenGold.Rules/include/opengold/scroll_key.h`. The later games' spells,
  above Pool's 56 or numbered anew, convert too. A spell the SRD has nothing
  like holds nothing: Poison, Sticks to Snakes, Slay Living, Invisibility to
  Animals, Fumble, Energy Drain, Destruction, Hold Animal, Fire Touch, Iron
  Skin, Meteor Swarm, Power Word Kill and Monster Summoning.
  - An arcane scroll is read by a Bard, Sorcerer, Warlock or Wizard, a divine
    one by a Cleric, Druid, Paladin or Ranger, and any by a level-13 Thief
    (Use Magic Device, with an Arcana check above level 1), once it is
    identified; the inventory lists an identified scroll's spells.
  - Quick members read a scroll's spell at an enemy, or to heal a creature at
    half its Hit Points or lower.
  - In a fight a spell is read from the Items menu ("Fireball (scroll)"), with
    the SRD scroll's DC. A spell with a choice, such as Contagion's ability or
    Magic Circle's creature type, has an entry for each. Outside combat, the
    inventory's Use opens the scroll's dialog: **Cast** for a spell that works
    there, and **Write to Spellbook**, which copies it into a Wizard's book. A
    scroll of several spells asks for one first, and a note says why either is
    refused.
  - Reading or copying a spell erases it from the original record; the scroll
    goes with its last spell. A Wizard's copied spells are kept with the hall
    training (`boon:scroll:<spell>`), so a save rebuilds the spellbook.
  - Magic Ink comes in a level for each spell level, 1 to 8 (the game has no
    level-9 spell), at 1000 gp a level; a bottle writes or copies a spell of
    its level or lower, and the lowest bottle that serves is used. The general
    store sells every level until a magic shop does. Copying takes a bottle and two hours of game time for each spell
    level.
  - **Writing a scroll**: in the Camp dialog's Cast / Use row, a caster
    carrying Magic Ink writes a scroll of one spell it can cast (a spell on its
    class's list it has prepared or knows, with a slot of the spell's level or
    a Mystic Arcanum; no cantrip). It takes a bottle of the spell's level or
    higher, two hours a spell level, and no spell slot. The scroll is arcane
    for a Bard, Sorcerer, Warlock or Wizard and divine for a Cleric, Druid,
    Paladin or Ranger, and is read like a found one. A written scroll has no
    original record; its item key holds its spell.
  - Shield, a reaction, can be copied from a scroll but not read from one: a
    reaction offers only a member's own spells. Knock is the same: a
    door asks only for a member's own.
- Fixed treasure lists show magic items under their original names ("Long
  Sword +2 Flame Tongue").
- **Identification** (#262,
  [MAGIC-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-magic-2-2026-10-18-identifying-magic-items)): a
  found item's name leaves out the words byte 53 hides, everywhere it is
  shown, including the rules' labels and the character sheet. The campaign
  hands the rules such an item's key with `:unidentified` added, so the rules
  name it without its enchantment and leave out its sheet notes; its bonus,
  power and curse still work. A shop's ID, in the inventory while shopping,
  charges 200 gp under SRD rules, even for an item with nothing hidden.
  Under Original rules the fee is 200 gp in Pool, Curse and Gateway, 100 gp
  in Secret, 100 steel in Champions and Death Knights, 20 steel in Dark
  Queen and 20 platinum in Pools of Darkness, Treasures and Unlimited Adventures.
- **Identify and Detect Magic** are cast outside combat. When a member can
  cast Identify, the inventory offers "Cast Identify" on the selected item,
  any item, so the offer does not tell magic items from plain ones. Detect
  Magic is cast from the exploration screen's Cast menu (or Camp's Cast /
  Use); for ten minutes of game time the inventory marks each magic item
  (an enchantment, a curse, charges or a spell) with "* ". The Cast menu
  offers the selected member's spells and features that Camp's Cast / Use
  offers.

<a id="docs-magic_items-open-questions"></a>
### Open questions

1. **Item powers above spell 56.** Powers 80 to 90 are named only by the items
   that use them (80 speed, 82 giant strength, 83 the javelin's lightning, 84
   paralysis, 85 healing, 86 disappearance, 87 the necklace's missiles, 88
   magic missiles, 89 displacement, 90 bodily health). What each one does in
   the original executable is not traced.
2. **Creatures with no traced area.** "Hero", "Theurgist", "Robber", the
   6th-level magic-user with the cloak and wand, the 7th-level thief and the
   7th-level dwarf fighter are never loaded by a constant record number. They
   may come from random encounter tables or registers.
3. **Pre-made parties.** The `SAVE` folder's characters were not checked for
   magic items.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/MAGIC_ITEMS.md).

<a id="docs-monk"></a>
## Monk

Levels 1–15 of the SRD 5.2.1 Monk (pp. 48–50). Unarmored Defense came earlier;
see [Armor](FEATS-GUIDE.md#docs-armor). Slow Fall is dropped (SRD-DECISIONS).

<a id="docs-monk-martial-arts-level-1"></a>
### Martial Arts (level 1)

- While the Monk wears no armor, holds no Shield and wields nothing or only
  Monk weapons (Simple Melee weapons and Martial Melee weapons with the Light
  property), its Unarmed Strikes and Monk weapons use the better of Strength
  and Dexterity for attack and damage rolls, and deal at least the Martial
  Arts die, a d6 through level 4. An Unarmed Strike deals 1d6 + that modifier
  Bludgeoning damage.
- **Unarmed Strike** (Bonus Action): one more Unarmed Strike against an enemy
  within 5 feet, from the Bonus Action list, then a click on the target. It
  carries no weapon's mastery or feat.
- Grapple and Shove are dropped (SRD-DECISIONS).
- Verification: `opengold_monk_tests` (Dexterity-based Unarmed Strikes and
  their damage, the Bonus Action strike, a dagger as a Monk weapon, no Martial
  Arts in armor, a dagger dealing the d6 and a two-handed quarterstaff keeping
  its d8, and a Shield ending Martial Arts and Unarmored Defense).

<a id="docs-monk-levels-24"></a>
### Levels 2–4

- Monks advance to level 15 ([Levels 5–15](FEATS-GUIDE.md#docs-monk-levels-515)).
- **Monk's Focus** (level 2): Focus Points equal to the Monk level, all back
  on a Short or Long Rest. They share the Action Surge store, which no Monk
  has, so vitals and checkpoints keep their format. From the Bonus Action list:
  - **Flurry of Blows** (1 Focus): two Unarmed Strikes at the chosen enemy
    within 5 feet; the second only if the first leaves it standing.
  - **Patient Defense: Disengage** (free), or **Disengage and Dodge** (1 Focus).
  - **Step of the Wind: Dash** (free), or **Disengage and Dash** (1 Focus). The
    doubled jump has no use.
- **Unarmored Movement** (level 2): 10 feet more Speed without armor or a
  Shield.
- **Uncanny Metabolism** (level 2, once per Long Rest; it shares Arcane
  Recovery's store): when Initiative is rolled and the Monk has spent Focus or
  lost Hit Points, the Initiative window (shared with Alert, now titled
  "Initiative") offers **Uncanny Metabolism**: all Focus Points back and 1d6 +
  the Monk level in Hit Points. A Monk with Alert picks either the swap or
  Uncanny Metabolism.
- Level 3 brings Deflect Attacks and the Warrior of the Open Hand (below).
  Level 4 brings a feat or ability points. Slow Fall is dropped
  (SRD-DECISIONS).
- Verification: `opengold_monk_tests` (the grants, four Focus and 40 feet at
  level 4, Flurry of Blows, Step of the Wind free and with a Focus Point (Dash
  and Disengage), Patient Defense free (no Dodge) and with a Focus Point (Dodge),
  no Focus option at 0 Focus, a Shield taking away Unarmored Movement, Uncanny
  Metabolism at Initiative and once per Long Rest), `opengold_archery_tests`
  (Monks advance).

<a id="docs-monk-deflect-attacks-and-open-hand-technique-level-3"></a>
### Deflect Attacks and Open Hand Technique (level 3)

- **Deflect Attacks** (Reaction): when an attack roll hits the Monk with
  Bludgeoning, Piercing or Slashing damage, play stops and the Monk is asked
  "You are hit. Deflect the attack ... or decline." (React/Decline, the attack
  total unseen, as for Shield). Deflecting lowers the hit's damage by 1d10 +
  Dexterity + Monk level. A critical hit can be deflected too.
- If that brings the damage to 0, the Monk spends a Focus Point and is near
  enough to the attacker (5 feet for melee, 60 for ranged), a second question
  asks whether to **redirect** it: the attacker makes a Dexterity save
  against 8 + Wisdom + Proficiency or takes 2d6 + Dexterity of the attack's
  type. Adaptation: the force always goes back at the attacker rather than at
  a chosen creature.
- Shield's question became a general hit-reaction question: the creature is
  asked once per command about each kind of moment (a hit, Magic Missile, a
  redirect), and its answers replay the command with the same dice.
  Checkpoints become `OGCOMBAT 40`.
- **Open Hand Technique**: Flurry of Blows is also offered as **Flurry of
  Blows: Addle / Push / Topple**, the technique applying to each of its hits.
  Addle: no Opportunity Attacks until the target's next turn. Push: a Strength
  save or pushed 15 feet. Topple: a Dexterity save or Prone. Adaptation: the
  technique is chosen with the Flurry, not after each hit.
- The computer always deflects and redirects when it can.
- Verification: `opengold_monk_tests` (the question and its checkpoint,
  Deflect's Reaction, the redirect question and its checkpoint, the redirect's
  Focus Point and save, Decline; Topple, Addle stopping Opportunity Attacks and
  Push's 15 feet), `opengold_wizard_spell_tests` (Shield
  still asked).

<a id="docs-monk-levels-515"></a>
### Levels 5–15

The Training Hall trains a Monk, like every class, to level 15, the game's cap
([LEVELS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-2-2026-10-15-level-cap-15)).

| Level | Gains |
| ---: | --- |
| 5 | Extra Attack; Stunning Strike; Martial Arts d8; Proficiency Bonus +3 |
| 6 | Empowered Strikes; Open Hand: Wholeness of Body; Unarmored Movement +15 feet |
| 7 | Evasion |
| 8 | A feat or ability points |
| 9 | Proficiency Bonus +4 (Acrobatic Movement is cut, SCOPE-2) |
| 10 | Heightened Focus; Self-Restoration; Unarmored Movement +20 feet |
| 11 | Open Hand: Fleet Step; Martial Arts d10 |
| 12 | A feat or ability points |
| 13 | Deflect Energy; Proficiency Bonus +5 |
| 14 | Disciplined Survivor; Unarmored Movement +25 feet |
| 15 | Perfect Focus |

- **Stunning Strike:** the A cycle offers "Melee attack (Stunning Strike)" once
  a turn while the Monk has Focus. On a hit it spends 1 Focus: the target makes
  a Constitution save against the Focus DC or is Stunned until the start of the
  Monk's next turn (Incapacitated, failing Strength and Dexterity saves, attacked
  with Advantage); on a success its Speed is halved and the next attack roll
  against it has Advantage. "Flurry of Blows: Stunning Strike" (2 Focus in
  all) tries it on the Flurry's first hit.
- **Empowered Strikes:** Unarmed Strikes deal Force damage instead of
  Bludgeoning, always: almost nothing resists Force, so the choice is never
  worth asking.
- **Wholeness of Body:** a Bonus Action heals the Martial Arts die + Wisdom
  modifier, a Wisdom modifier's worth of uses (at least 1) per Long Rest.
- **Evasion:** as the [Rogue's](FEATS-GUIDE.md#docs-rogue).
- **Heightened Focus:** Flurry of Blows makes three Unarmed Strikes, and
  Patient Defense with Focus also gives two Martial Arts dice of Temporary Hit
  Points. "Step of the Wind: Disengage and Dash, carrying an ally (1 Focus)"
  is offered for each ally beside the Monk, Large or smaller, standing or not
  (pulling a fallen friend out of melee is its use). The ally steps into each
  square the Monk leaves for the rest of the turn, provoking nothing; zones it
  passes through do not affect it.
- **Self-Restoration:** at the end of each of its turns, one of Charmed,
  Frightened or Poisoned ends on the Monk, without asking.
- **Fleet Step:** after any other Bonus Action, the A cycle still offers Step
  of the Wind that turn.
- **Deflect Energy:** Deflect Attacks is asked about hits of any damage type.
- **Disciplined Survivor:** proficiency in every saving throw. A failed save a
  20 could pass is rolled again for a Focus Point, without asking, after Heroic
  Inspiration; the combat log shows it with the new roll
  ([LEVELS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-2-2026-10-15-level-cap-15)). Like
  Indomitable, it does not reroll the save repeated at the end of a turn.
- **Perfect Focus:** a Monk with fewer than 4 Focus Points when a fight starts
  has 4 (Uncanny Metabolism, when used, restores them all anyway).
- Verification: `opengold_monk_levels_tests` (the campaign to 15, grants,
  Unarmored Movement, save proficiencies, Extra Attack,
  Stunning Strike and on Flurry, Empowered Strikes, Wholeness of Body,
  Heightened Focus and the carried ally, Fleet Step and its checkpoint,
  Deflect Energy, Disciplined Survivor's reroll, Perfect Focus).

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/MONK.md).

<a id="docs-paladin"></a>
## Paladin

Milestone [#8](https://github.com/stdarg/OpenGoldBox/issues/8), delivered class by
class ([CLASS-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-1-2026-10-04-finishing-levels-14-for-all-classes)).
SRD 5.2.1 pp. 52–56. This page grows with each Paladin increment.

| Level | Feature | Status |
| --- | --- | --- |
| 1 | Spellcasting | Delivered (rules 0.6.65) |
| 1 | Weapon Mastery | Delivered earlier ([Weapon Mastery](FEATS-GUIDE.md#weapon-mastery)) |
| 1 | Lay On Hands | Delivered in combat (rules 0.6.66) and in camp (rules 0.6.74); curing Poisoned in combat (rules 0.6.163) and in camp (rules 0.6.168) |
| 2 | Fighting Style | Delivered earlier ([Fighting Style routes](FEATS-GUIDE.md#fighting-style-routes)); Blessed Warrior delivered (rules 0.6.72) |
| 2 | Paladin's Smite | Delivered with Divine Smite and Searing Smite (rules 0.6.69) |
| 3 | Channel Divinity, Oath of Devotion | Delivered (rules 0.6.73): Sacred Weapon and the oath spells; Divine Sense left out (CLASS-4) |
| 4 | Ability Score Improvement | Delivered earlier |
| 5 | Extra Attack, level-2 spells | Delivered (rules 0.6.203) |
| 5 | Faithful Steed | Cut with Find Steed ([CLOSE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-close-1-2026-10-29-the-last-srd-choices)) |
| 6 | Aura of Protection | Delivered (rules 0.6.203) |
| 7 | Aura of Devotion | Delivered (rules 0.6.203) |
| 8 | Ability Score Improvement | Delivered (rules 0.6.203) |
| 9 | Abjure Foes, level-3 spells | Delivered (rules 0.6.205): Beacon of Hope and Dispel Magic |
| 10 | Aura of Courage | Delivered (rules 0.6.205) |
| 11 | Radiant Strikes, a third Channel Divinity | Delivered (rules 0.6.206) |
| 12 | Ability Score Improvement | Delivered (rules 0.6.206) |
| 13 | Level-4 spells | Delivered (rules 0.6.207): Aura of Life, Banishment, Death Ward; Freedom of Movement and Guardian of Faith from the oath |
| 14 | Restoring Touch | Delivered (rules 0.6.207) |
| 15 | Smite of Protection | Delivered (rules 0.6.207), as +2 AC and +2 to Dexterity saves ([LEVELS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-2-2026-10-15-level-cap-15)) |

<a id="docs-paladin-levels-515"></a>
### Levels 5–15

The Paladin advances to level 15
([LEVELS-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-1-2026-10-14-levels-510),
[LEVELS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-2-2026-10-15-level-cap-15)); in the
campaign the Training Hall trains it to level 15.

- **Extra Attack** (5): two attacks with each Attack action.
- **Spellcasting:** four level-1 slots from level 5; two level-2 slots at 5
  and 6, three from 7. Prepared spells 6, 6, 7, 7. The Paladin list gains its
  level-2 spells: Aid, Lesser Restoration, Magic Weapon, Prayer of Healing,
  Protection from Poison, Shining Smite and Warding Bond. Find Steed, Gentle
  Repose, Locate Object and Zone of Truth are cut (CLOSE-1, DM-1, DM-3).
- **Oath of Devotion spells** (5): Aid is always prepared (Zone of Truth is
  cut).
- **Smites from a level-2 slot:** after a melee hit the Bonus Action list also
  offers "Divine Smite (level 2 slot)", 3d8 Radiant (4d8 against a Fiend or
  an Undead), and **Shining Smite**: 2d6 Radiant, and until the Paladin's
  Concentration ends (up to 1 minute) attack rolls against the target have
  Advantage and it cannot be Invisible. From level 9 both are offered from a
  level-3 slot too, one die more ([Spell slots](SPELLCASTING-GUIDE.md#docs-spell-slots)); a higher
  Searing Smite's burn deals one die more too.
- **Aura of Protection** (6): the Paladin and its allies within 10 feet, in a
  clear line, add the Paladin's Charisma modifier (at least +1) to saving
  throws, including repeated saves, Concentration saves and death saves. The
  combat log names its share with the roll: "Wisdom save: d20 12 + 5 (Aura of
  Protection +3) vs DC 14", "death save: 7 + 3 (Aura of Protection)". The aura is off while the Paladin is unconscious or
  Incapacitated. A creature in two Paladins' auras gets the larger bonus (the
  SRD lets it choose one).
- **Aura of Devotion** (7): the Paladin and allies in its Aura of Protection
  cannot be Charmed, and a Charm on an ally has no effect while it is there.
- **Ability Score Improvement** (8): a feat or ability points.
- **Level-3 spells** (9): two level-3 slots and nine prepared spells. The
  Oath of Devotion keeps Beacon of Hope and Dispel Magic prepared. Every
  Paladin spell can be cast from a higher slot when that changes it
  ([Spell slots](SPELLCASTING-GUIDE.md#docs-spell-slots)); Aid then adds 5 more Hit Points a level,
  Heroism takes one more creature, Prayer of Healing heals 1d8 more.
- **Beacon of Hope** (Concentration, up to 1 minute): every ally within 30
  feet, the Paladin included, has Advantage on Wisdom saves (repeated ones too)
  and death saves, and healing restores its dice's maximum, logged as
  "healing is maximized (Beacon of Hope)". The SRD lets the caster choose any
  number of creatures in range; the game takes every ally, since leaving one
  out gains nothing.
- **Dispel Magic** (Action, 120 feet): aimed at one square, like an area
  spell. Every spell of the slot's level or lower on the creature there ends,
  and so does every spell area covering the square (Darkness, Web, Fog Cloud
  and the others), as [LEVELS-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-1-2026-10-14-levels-510)
  asked. A Concentration spell ends whole, on every creature it touched. A
  higher spell needs a check: d20 + the spellcasting modifier against 10 + its
  level, shown in the combat log.
- **Remove Curse** (Action, touch): every curse on the creature ends: Hex
  ("You place a curse", SRD p. 141), Bestow Curse, a Mummy's Rotting Fist and
  a cursed item's hold ([Original magic items](FEATS-GUIDE.md#docs-magic_items-in-opengoldbox)). The
  spell is offered only on a cursed creature.
- **Revivify** (Action, 10 feet: the adjacent square and one more, in place
  of touch, [LEVELS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-2-2026-10-15-level-cap-15)):
  on an ally who died no more than a minute (10 rounds) ago, while the party
  purse holds the offering of 300 gp times the ally's level
  ([LEVELS-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-1-2026-10-14-levels-510)). A member who
  dies is "Fallen" for that minute, which keeps running after the fight. The
  ally returns with 1 Hit Point, Prone; the combat log names the offering, and
  the campaign takes it from the purse's coins, making change. Click the fallen ally on the
  battlefield. Right after a fight the camp's Cast / Use list offers it on a
  member still Fallen, paid the same way. A member dead before the fight began
  died too long ago.
- **Magic Circle** (a minute's casting): the A cycle offers one entry per
  creature type ("Magic Circle: Fey"; Celestials, Elementals, Fey, Fiends,
  Undead), aimed at a square within 10 feet; the circle's 10-foot radius
  shows pale blue. Casting takes the Paladin's Action on each of its next ten
  turns, under Concentration; broken early, the spell fails and the slot is
  kept. Once it stands (for an hour, the fight's length) a creature of that
  type cannot enter it, and attacks those inside with Disadvantage. A fight
  offers it only from the lowest slot left. In camp the Cast / Use list
  offers the same entries, from each slot level: the ward lasts an hour, an
  hour more for each level above 3, and a rest interruption made up only of
  that type is kept away ("The Magic Circle keeps the creatures away") and the
  rest completes. The reversed circle that traps a creature inside, and
  choosing several types at once, are left out.
- **Abjure Foes** (9): a Magic action and a Channel Divinity use. The A cycle
  offers it on each enemy the Paladin sees within 60 feet; creatures are
  chosen one click at a time, up to the Charisma modifier (at least 1), as for
  Bless ([CLASS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-2-2026-10-04-choosing-several-targets)). Each makes a Wisdom save or is
  Frightened of the Paladin for a minute or until it takes damage; on its
  turns it does only one of moving, an action or a Bonus Action, as Daze
  allows. No repeated save.
- **Aura of Courage** (10): the Paladin and allies in its Aura of Protection
  cannot be Frightened, and a Frightened ally's fear has no effect while it is
  there. A Mummy's Dreadful Glare, for one, frightens the party.
- **Radiant Strikes** (11): a hit with a Melee weapon or an Unarmed Strike
  deals an extra 1d8 Radiant damage, doubled on a critical hit. Channel
  Divinity has three uses, and the Paladin a third level-3 slot.
- **Ability Score Improvement** (12): a feat or ability points.
- **Level-4 spells** (13): one level-4 slot, two from 15; eleven prepared
  spells, twelve at 15. The Oath of Devotion keeps Freedom of Movement and
  Guardian of Faith prepared. Locate Creature is cut (DM-3).
- **Death Ward** (8 hours, touch): the first drop to 0 Hit Points, even one
  that would kill outright, leaves 1 Hit Point and ends the spell. It lasts
  into later fights, as Aid does
  ([LEVELS-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-1-2026-10-14-levels-510)), and can be
  cast in camp from the Cast / Use list.
- **Aura of Life** (Concentration, up to 10 minutes): allies within 30 feet of
  the Paladin, in a clear line, resist Necrotic damage, and one at 0 Hit Points
  regains 1 as its turn starts ("stirs in the Aura of Life"). Life Drain
  cannot lower their Hit Point maximum.
- **Freedom of Movement** (1 hour, touch): Difficult Terrain, an unconscious
  enemy's square included, costs nothing extra; Ray of Frost cannot slow the
  creature; and Hold Person, Web, Entangle and Ensnaring Strike, every
  Paralyzed or Restrained effect in the game, have no hold on it.
- **Guardian of Faith** (8 hours, 30 feet): aimed at an unoccupied square like
  Misty Step. The guardian holds that one square, as every creature in the
  game does whatever its size, and enemies cannot pass it. An enemy that comes
  within 10 feet of it, or starts its turn there, makes a Dexterity save: 20
  Radiant damage, 10 on a success, once a turn. It vanishes once it has dealt
  60, and with the fight. The battlefield shows it as a pale gold circle.
- **Banishment** (Concentration, up to 1 minute, 30 feet): a Charisma save or
  the creature leaves the field. It disappears from the battlefield, its turns
  pass, and nothing can target it or catch it in an area. When the
  Concentration ends early it returns to its square, or the nearest open one.
  After a full minute an Aberration, a Celestial, an Elemental, a Fey or a
  Fiend never returns and counts as defeated
  ([LEVELS-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-1-2026-10-14-levels-510)); any other
  creature returns. A level-5 slot (Paladin 17) would add a creature.
- **Restoring Touch** (14): the Bonus Action list's "Lay On Hands: Restoring
  Touch (5 per condition)" ends every listed condition on an adjacent ally,
  or the Paladin, for 5 points each, most disabling first (Paralyzed, Stunned,
  Blinded, Frightened, Charmed) while the pool lasts. Deafened is not modeled
  (DEAF-1).
- **Smite of Protection** (15): casting Divine Smite gives the Paladin and its
  allies in the Aura of Protection +2 AC and +2 to Dexterity saves, in place
  of Half Cover, until the start of the Paladin's next turn
  ([LEVELS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-2-2026-10-15-level-cap-15)).

Verification: `opengold_paladin_levels_tests` (64,000 XP training it to 10,
features by level, prepared counts, Aid always prepared, the level-2 spells
preparable, slots at 5 and 7, a campaign round trip, Extra Attack, both
level-2 smites and their slots, Shining Smite's effect and checkpoint, the
aura's save bonus at 5, 10 and 20 feet, its death-save bonus, casting from a
level-3 slot, Abjure Foes' choice, save, checkpoint and end on damage, Beacon
of Hope's maximized healing, Dispel Magic ending Shining Smite, Radiant
Strikes, Death Ward against a brute's hit, Aura of Life raising a fallen ally,
Freedom of Movement on Difficult Terrain, the guardian's save and checkpoint,
Banishment's absence, return and a Fey's defeat after a minute, Restoring
Touch ending Blinded, Smite of Protection's AC until the next turn, Remove
Curse ending Hex, Revivify's offering and the campaign's payment, and Magic
Circle's casting, completion, warded square, broken casting and camp ward).
The camp ward's path through the original's rest-interruption script is not
covered by a test.

<a id="docs-paladin-channel-divinity-and-the-oath-of-devotion"></a>
### Channel Divinity and the Oath of Devotion

- Level three grants Channel Divinity (two uses; a Short Rest restores one, a
  Long Rest all) and the Oath of Devotion, the SRD's only Paladin oath, so it is
  taken automatically.
- **Sacred Weapon** spends one use. It comes with the Attack action, so it is
  offered in the A cycle (Space uses it) while the Action is unspent, and costs
  no Action. For 10 minutes the Paladin adds its Charisma modifier (at least +1)
  to attack rolls with Melee weapons. The A cycle offers it twice: "Sacred
  Weapon" keeps the weapon's own damage and "Sacred Weapon (Radiant)" makes its
  hits Radiant, for the whole 10 minutes
  ([SACRED-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-sacred-1-2026-10-12-sacred-weapons-damage-is-the-players-choice)).
  It ends when the Paladin drops to 0 Hit Points. Its light is not modeled. The
  party AI uses it, with the weapon's own damage, before its first melee attack.
- Divine Sense is left out: every creature in combat is already visible
  ([CLASS-4](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-4-2026-10-05-divine-sense)).
- The oath spells, Protection from Evil and Good and Shield of Faith, are always
  prepared from level three and not counted. A spell that becomes always
  prepared (these, or Divine Smite at level two) frees its earlier place on the
  level-up, and can no longer be chosen as a prepared spell.

Verification: `opengold_paladin_spell_tests` (Sacred Weapon's cost, its attack
bonus, Radiant damage against a target resisting Slashing, a checkpoint, no
Sacred Weapon below level three), `opengold_spell_access_tests` (oath spells
freeing their place, a doubled preparation refused, Channel Divinity's two uses
and Short Rest recovery) and `opengold_godot_sacred_weapon` (A cycle and Space,
English and Spanish).

<a id="docs-paladin-blessed-warrior"></a>
### Blessed Warrior

- At level two the Fighting Style dropdown also offers **Blessed Warrior**
  instead of a Fighting Style feat. The Paladin learns two Cleric cantrips,
  cast with Charisma, chosen on the level-up Spell Choices page ("Blessed
  Warrior cantrips"). One may be replaced with another Cleric cantrip on each
  later Paladin level ([Replacing choices](FEATS-GUIDE.md#docs-level-swaps)).
- Changing the style on the first page drops the cantrip picks with it.
- A new rules call, `spell_choice_sheet`, gives the level-up page the sheet
  with the chosen style, so the page offers exactly what the level-up applies.

Verification: `opengold_spell_access_tests` (the option, two Cleric cantrips
only with Blessed Warrior, a non-Cleric cantrip refused atomically, Sacred
Flame in the profile and offered in combat, save round trip). With
`OPENGOLD_GAME_DIR` it writes `blessed-warrior-ui.ogs` for
`tests/blessed_warrior_view_tests.gd` (English and Spanish: choose Blessed
Warrior, learn Sacred Flame by keyboard, switch to Defense and back, confirm,
save). Run it like the Cleric check:

```bash
OPENGOLD_GAME_DIR=/path/to/POOLRAD cmake -DGODOT=godot -DPROJECT=$PWD/src/OpenGoldBox/godot \
    -DSCRIPT=$PWD/tests/blessed_warrior_view_tests.gd \
    "-DEXPECTED=Blessed Warrior view checks passed" \
    "-DARGS=--blessed-fixture=$PWD/build/blessed-warrior-ui.ogs" -P tests/run_godot_test.cmake
```

<a id="docs-paladin-spellcasting"></a>
### Spellcasting

- Charisma is the spellcasting ability. Level-one slots: 2, 2, 3, 3 at Paladin
  levels 1–4; no level-two slots before level 5.
- Prepared spells: 2, 3, 4, 5 at levels 1–4, chosen from the Paladin list at
  creation (in the Spell Choices step, which now appears for Paladins) and added
  at each level-up, with earlier choices locked.
- After a Long Rest a Paladin may replace **one** prepared spell (a Cleric may
  replace any). The shared rest window enforces this.
- The Paladin list in the game holds Bless, Command, Cure Wounds, Detect Magic,
  Divine Favor, Divine Smite, Heroism, Protection from Evil and Good, Searing
  Smite and Shield of Faith. Detect Magic is cast outside combat
  ([Original magic items](FEATS-GUIDE.md#docs-magic_items-in-opengoldbox)).
- Spells a feature keeps prepared (Divine Smite from level 2) are listed apart
  and not counted against the prepared spells.

<a id="docs-paladin-lay-on-hands"></a>
### Lay On Hands

- A pool of five Hit Points per Paladin level, refilled by a Long Rest (not a
  Short Rest) and growing by five at each level-up.
- In combat, as a Bonus Action, the Paladin touches itself or an ally within 5
  feet whose healing can take effect, including one at 0 Hit Points. It restores
  what the target is missing, up to the pool, and the pool loses only the Hit
  Points actually restored. (The SRD lets the player choose a smaller amount;
  healing exactly what is missing is the adaptation used here.)
- In the game it is the **Lay On Hands** entry of the Bonus Action list: choose
  it, press **Use Bonus Action**, then click the ally. The automatic combat
  policy uses it, before any healing spell, on an ally below half Hit Points.
- Outside combat it is used from the Camp dialog's **Cast / Use** row, like the
  healing spells ([Camp actions](RECOVERY-GUIDE.md#rest-resources-cast--use-in-camp)).
- **Lay On Hands: cure Poisoned (5)** is a second entry in the Bonus Action
  list: 5 points end Poisoned on the Paladin or an adjacent ally (rules
  0.6.163). The Camp dialog's **Cast / Use** row offers it too (rules 0.6.168)
  while the pool holds 5 points; it refuses a member who is not Poisoned.
- The pool is saved in the character's vital state (`SRD13`) and in combat
  checkpoints (`OGCOMBAT 77`).

Verification: `opengold_lay_on_hands_tests` (offers, healing amount, spending,
dying ally, checkpoint, rest and level growth, campaign round trip, curing
Poisoned for 5 points only when someone is Poisoned),
`opengold_camp_action_tests` (the cure in camp) and
`opengold_godot_lay_on_hands` (the Bonus Action list, Use and a click on the
ally, in English and Spanish).

<a id="docs-paladin-smites"></a>
### Smites

- Divine Smite and Searing Smite are cast as a Bonus Action immediately after
  the Paladin's own hit with a Melee weapon or an Unarmed Strike, against the
  creature hit, while it still stands. Any other command, or the next turn, ends
  the chance; resolving that hit's weapon-mastery choice does not.
- Divine Smite: 2d8 Radiant damage, 3d8 against a Fiend or an Undead. Searing
  Smite: 1d6 Fire damage, then at the start of each of the target's turns 1d6
  Fire damage and a Constitution save against the Paladin's spell save DC; a
  success ends it, and it lasts at most 1 minute. The damage is part of the
  attack, so a critical hit doubles the smite's dice. A slot cast spends one
  level-one slot (one slot per turn, as for every spell).
- Paladin's Smite (level 2): Divine Smite is always prepared and can be cast
  once without a slot, restored by a Long Rest.
- In the game the smites appear in the Bonus Action list right after the hit:
  "Divine Smite (Paladin's Smite)", "Divine Smite" and "Searing Smite"; Use
  casts it on the creature just hit. The automatic combat policy uses the free
  smite at its first chance and keeps slots for healing.
- Monsters now carry an SRD creature type in the rules content (`type` rows):
  the Slums kobolds are Dragons, goblins and bugbears Fey, and the rest
  Humanoid. Characters are Humanoid.
- The free use and Channel Divinity are saved in the vital state
  (`SRD13`); the open smite chance is saved in combat checkpoints (`OGCOMBAT 77`).

Verification: `opengold_smite_tests` (the window after own-turn melee hits only,
closing on other commands, free and slot casts, the extra die against a Fiend,
Searing Smite's burn and save with failing and succeeding saves, doubled smite
dice after a critical hit, checkpoints,
Long Rest recovery) and `opengold_godot_smite` (the Bonus Action list after a
hit and Use, in English and Spanish).

<a id="docs-paladin-buffs-and-concentration"></a>
### Buffs and Concentration

- **Shield of Faith** (Bonus Action, 60 feet, Concentration up to 10 minutes):
  +2 AC. **Heroism** (Action, touch, Concentration up to 1 minute): Temporary
  HP equal to the caster's spellcasting modifier at the start of each of the
  target's turns, kept only when higher than what it has, and Immunity to
  Frightened. **Divine Favor** (Bonus Action, self, 1 minute): weapon hits deal an
  extra 1d4 Radiant damage, doubled on a critical hit.
- Concentration: a caster holds one Concentration spell; casting another ends
  the first and removes its effects. Damage calls for a Constitution save
  against half the damage (10–30); dropping to 0 Hit Points ends it.
  Concentration is tracked in combat only and ends when the combat ends (an
  adaptation; outside combat no spell needs it yet). It is saved in combat
  checkpoints (`OGCOMBAT 77`).
- **Bless** (Action, 30 feet, Concentration up to 1 minute; Cleric and
  Paladin): up to three creatures, four from a level-two slot, add 1d4 to their
  attack rolls and saving throws, Concentration saves and repeated saves
  included. Choosing creatures follows CLASS-2: the first choice starts it and
  spends nothing; each click on a creature adds or removes it; the spell is cast
  when the third is chosen, or earlier with **Cast spell** (the End button) or
  Space; Escape cancels. An open choice is saved in combat checkpoints
  (`OGCOMBAT 77`).
- **Protection from Evil and Good** (Action, touch, Concentration up to 10
  minutes; Cleric and Paladin): Aberrations, Celestials, Elementals, Fey, Fiends
  and Undead attack the warded creature with Disadvantage. The spell needs no
  holy water (CLASS-3). Its protection against being Charmed, Frightened or
  possessed is not modeled. The undead and the Slums goblins and bugbears (Fey),
  among others, are affected.
- **Command** (Action, 60 feet; Cleric and Paladin): a creature
  the caster can see makes a Wisdom save or obeys on its next turn. Each option
  is its own entry in the A cycle (Command: Approach, Flee, Grovel, Halt).
  Approach moves it to the reachable cell nearest the caster and ends its turn
  within 5 feet; Flee moves it to the reachable cell farthest away, Dashes and
  moves on; Grovel makes it Prone and ends its turn; Halt ends its turn without
  moving or acting (it keeps its Reaction). Drop is left out: the game has no
  dropped gear. A level-two slot commands two creatures, chosen as for Bless
  (CLASS-2), each saving separately. A newer Command replaces an older one.
- In the game: A cycles to the spell, then click the ally (a click on an ally
  now targets it whenever the selected action can) or press Space.

Verification: `opengold_godot_bless` chooses, cancels and casts Bless through
the game controls in English and Spanish. `opengold_paladin_spell_tests` (Bless's
choice, cancel, early and automatic casts, and its attack bonus; AC, a second Concentration spell
ending the first, Temporary HP at the target's turn, Divine Favor's damage, the
Concentration save after damage, ending with the combat, and Protection from
Evil and Good's Disadvantage against a Fiend but not a Humanoid, and each
Command option, its checkpoint, and a level-two Command on two creatures).
`opengold_godot_command` casts Command: Grovel from the A cycle in English and
Spanish and the shared
spell-table checks, which now also probe Paladins.

Cleric and Paladin share one table of class-list casters in
`spell_access.cpp` (`PreparedCaster`): cantrip and prepared counts, highest
slot level and the rest rule per class level.

Verification: `opengold_spell_access_tests` (`tests/paladin_choices_checks.h`)
checks counts, eligible and rejected preparations, Charisma, the Spell Choices
step, slots and prepared spells through level 4, locked level-up preparation
and a save round trip. `tests/training_view_tests.gd` confirms a Paladin reaches
Spell Choices after Training. `paladin_choices_checks.h` tests the one-swap
Long Rest rule.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/PALADIN.md).

<a id="docs-ranger"></a>
## Ranger

Milestone [#8](https://github.com/stdarg/OpenGoldBox/issues/8), delivered class by
class ([CLASS-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-1-2026-10-04-finishing-levels-14-for-all-classes)).
SRD 5.2.1 pp. 57–60. This page grows with each Ranger increment.

| Level | Feature | Status |
| --- | --- | --- |
| 1 | Spellcasting | Delivered (rules 0.6.75) |
| 1 | Favored Enemy | Delivered (rules 0.6.75) |
| 1 | Weapon Mastery | Delivered earlier ([Weapon Mastery](FEATS-GUIDE.md#weapon-mastery)) |
| 2 | Deft Explorer | Nothing to deliver in levels 1–4 ([2026-09-30 simplification](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-2026-09-30-simplification)) |
| 2 | Fighting Style | Delivered earlier ([Fighting Style routes](FEATS-GUIDE.md#fighting-style-routes)); Druidic Warrior delivered (rules 0.6.76) |
| 3 | Ranger Subclass (Hunter) | Delivered (rules 0.6.77); Hunter's Prey changes after a rest (rules 0.6.175) |
| 4 | Ability Score Improvement | Delivered earlier |
| 5 | Extra Attack, level-2 spells | Delivered (rules 0.6.210) |
| 6 | Roving | Speed delivered (rules 0.6.210); Climb and Swim Speeds cut (SCOPE-2) |
| 7 | Defensive Tactics (Hunter) | Delivered (rules 0.6.210) |
| 8 | Ability Score Improvement | Delivered (rules 0.6.210) |
| 9 | Expertise, level-3 spells | Delivered (rules 0.6.211) |
| 10 | Tireless | Temporary Hit Points delivered (rules 0.6.211); the Exhaustion half has nothing to act on |
| 11 | Superior Hunter's Prey (Hunter) | Delivered (rules 0.6.211) |
| 12 | Ability Score Improvement | Delivered (rules 0.6.211) |
| 13 | Relentless Hunter, level-4 spells | Delivered (rules 0.6.212) |
| 14 | Nature's Veil | Delivered (rules 0.6.212) |
| 15 | Superior Hunter's Defense (Hunter) | Delivered (rules 0.6.212) |

<a id="docs-ranger-levels-515"></a>
### Levels 5–15

The Ranger advances to level 15, the game's cap
([LEVELS-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-1-2026-10-14-levels-510),
[LEVELS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-2-2026-10-15-level-cap-15)).

- **Extra Attack** (5): two attacks with each Attack action.
- **Spellcasting:** four level-1 slots from level 5; two level-2 slots at 5
  and 6, three from 7. Prepared spells 6, 6, 7, 7 (SRD p. 58). The Ranger
  list gains its level-2 spells: Aid, Barkskin, Gust of Wind, Lesser
  Restoration, Magic Weapon, Protection from Poison, Silence and Spike Growth.
  Animal Messenger, Darkvision, Enhance Ability, Find Traps, Locate Animals or
  Plants, Locate Object and Pass without Trace are cut (DM-1, DM-3).
- **Favored Enemy:** three free Hunter's Marks per Long Rest from level 5,
  four from 9, five from 13.
- **Ensnaring Strike** from a level-2 slot: "Ensnaring Strike (level 2 slot)"
  in the Bonus Action list after a hit; its vines deal 2d6 at the start of
  each of the target's turns.
- **Roving** (6): Speed +10 feet without Heavy armor. Its Climb and Swim
  Speeds are cut (SCOPE-2).
- **Defensive Tactics** (Hunter 7): chosen in the level-up Training dropdown,
  and changed after any rest in the rest window's own section, as the Hunter's
  Prey is.
  - **Escape the Horde:** Opportunity Attacks against the Ranger have
    Disadvantage.
  - **Multiattack Defense:** a creature that hits the Ranger with an attack
    roll has Disadvantage on its other attack rolls against the Ranger until
    that turn ends.
- **Ability Score Improvement** (8 and 12): a feat or ability points.
- **Expertise** (9): two skills the Ranger is proficient in, chosen in the
  level-up Training dropdown ("Ranger Expertise"), as the Rogue's at 6.
- **Level-3 spells** (9): two level-3 slots at 9 and 10, three from 11;
  prepared spells 9, 9, 10, 10 at levels 9–12. The list gains Conjure
  Animals, Dispel Magic, Plant Growth, Protection from Energy, Revivify and
  Wind Wall (below). Daylight, Meld into Stone, Nondetection, Speak with
  Plants, Water Breathing and Water Walk are cut (LEVELS-1).
- **Tireless** (10): a Magic action gives the Ranger 1d8 + its Wisdom
  modifier (at least 1) Temporary Hit Points, as many times as its Wisdom
  modifier (at least once) per Long Rest ("Tireless" in the resources). The
  game has no Exhaustion, so the Short Rest's lowering of it does nothing.
- **Superior Hunter's Prey** (Hunter 11): once a turn, after the Ranger
  damages the creature its Hunter's Mark marks on its own turn, the A cycle
  offers **Superior Hunter's Prey** against each other enemy it can see within
  30 feet of that creature; the click deals the mark's 1d6 Force damage to it
  (LEVELS-2). The party AI uses it whenever it is offered.
- **Relentless Hunter** (13): damage never forces a Concentration save while
  the Ranger's Concentration holds Hunter's Mark; dropping to 0 Hit Points
  still ends it.
- **Level-4 spells** (13): one level-4 slot at 13 and 14, two at 15;
  prepared spells 11, 11, 12 at levels 13–15; five free Hunter's Marks from
  13. The list gains Conjure Woodland Beings, Dominate Beast, Freedom of
  Movement and Stoneskin (below); Locate Creature is cut (LEVELS-1).
- **Nature's Veil** (14): a Bonus Action makes the Ranger Invisible until the
  end of its next turn, as many times as its Wisdom modifier (at least once)
  per Long Rest ("Nature's Veil" in the Bonus Action list and resources).
  Attacking does not end it.
- **Superior Hunter's Defense** (Hunter 15): when an attack hits the Ranger,
  the React/Decline prompt offers it (LEVELS-2); the Reaction gives
  Resistance to the hit's damage type, this hit included, until the turn
  ends. Like Uncanny Dodge it answers attack hits only.
- Verification: `opengold_ranger_levels_tests` (the campaign's stop at 15,
  features by level, prepared counts 5 at level 4 to 12 at 15, the level-2
  to level-4 spells preparable, slots, Favored Enemy's count, Roving, Extra
  Attack, Escape the Horde on an Opportunity Attack, Multiattack Defense
  after a hit and not after a miss, the rest swap, Ensnaring Strike from a
  level-2 slot and its checkpoint, a campaign round trip, Expertise at 9,
  Tireless, Superior Hunter's Prey's targets and checkpoint, Relentless
  Hunter against a Concentration save at 12, Nature's Veil's Disadvantage,
  Superior Hunter's Defense's prompt, and each level-3 and level-4 spell
  below).

<a id="docs-ranger-the-level-3-spells"></a>
#### The level-3 spells

- **Protection from Energy** (Action, touch, Concentration up to 1 hour): the
  A cycle offers one entry per type, Acid, Cold, Fire, Lightning or Thunder;
  the creature resists it.
- **Conjure Animals** (Action, 60 feet, Concentration up to 10 minutes): aimed
  like Entangle, a Large pack of spirits fills two squares by two. Each enemy
  the Ranger can see makes a Dexterity save the first time in a turn it comes
  within 10 feet of the pack (moving there, or the pack moving near it) or
  ends its turn there, taking 3d10 Slashing damage on a failure (1d10 more for
  each slot level above 3). The Ranger has Advantage on Strength saves within
  5 feet of its pack. After the Ranger moves on its turn, **Move spirit pack**
  in the A cycle moves the pack up to 30 feet; adaptation: as with Moonbeam,
  the click picks a creature, and the pack goes to the free space it can
  reach nearest that creature.
- **Wind Wall** (Action, 120 feet, Concentration up to 1 minute): a straight
  wall 50 feet long through the aimed square; the A cycle offers it
  horizontal, vertical or along either diagonal (LEVELS-3). Each creature in
  it makes a Strength save against 4d8 Bludgeoning damage, half on a success.
  Ranged weapon attacks shot across the wall miss ("The wind deflects the
  shot."). Its wall is drawn on the map. Small flying creatures and gases are
  not modeled.
- **Plant Growth** (Action, 150 feet, Overgrowth only): every square with
  ordinary plants within 100 feet of the aimed square becomes overgrown for
  the rest of the fight: moving into one costs 20 feet (4 feet for each foot).
  A square has plants when the original's map square it comes from is open to
  the sky ([outdoor areas](PROJECT-REFERENCE.md#docs-outdoor-areas), LEVELS-1); indoors the spell
  does nothing. The caster cannot exclude areas. The Scoured Lands' barren
  ground, which grows plants only after Yarash is defeated, is not modeled.
  Enrichment has nothing to act on.
- Combat checkpoints became `OGCOMBAT 56` (the battlefield's plants, each
  zone's slot level, Superior Hunter's Prey's state, a dominated creature's
  side).

<a id="docs-ranger-the-level-4-spells"></a>
#### The level-4 spells

- **Stoneskin** (Action, touch, Concentration up to 1 hour): Resistance to
  Bludgeoning, Piercing and Slashing damage.
- **Conjure Woodland Beings** (Action, Concentration up to 10 minutes):
  spirits fill a 10-foot Emanation around the Ranger, drawn on the map. Each
  enemy the Ranger can see makes a Wisdom save the first time in a turn the
  Emanation reaches it (the Ranger moving near it, or it moving into the
  Emanation) or it ends its turn there, taking 5d8 Force damage, half on a
  success (1d8 more for each slot level above 4). While it lasts, the Bonus
  Action list offers **Disengage (Conjure Woodland Beings)**.
- **Dominate Beast** (Action, 60 feet, Concentration up to 1 minute): offered
  only against a Beast. On a failed Wisdom save (with Advantage, since the
  party is fighting it) the creature is Dominated: it fights on the party's
  side and takes its turns right after the Ranger, under the player's
  control ([LEVELS-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-1-2026-10-14-levels-510)'s
  shared system for summoned and controlled creatures). One that has already
  acted in the round it was dominated waits for the next round. Whenever it
  takes damage it saves again, and a success ends the spell. It makes an
  Opportunity Attack only with the Ranger's Reaction too, spending both. It
  still counts as an enemy for the fight's outcome: the fight is not won
  while it stands. When the spell ends it returns to its own side.

<a id="docs-ranger-spellcasting"></a>
### Spellcasting

- Wisdom is the spellcasting ability. Level-one slots: 2, 2, 3, 3 at Ranger
  levels 1–4.
- Prepared spells: 2, 3, 4, 5 at levels 1–4, chosen from the Ranger list at
  creation (Spell Choices step), added at each level-up with earlier choices
  locked, and after a Long Rest one prepared spell may be replaced, as for a
  Paladin.
- The Ranger list in the game holds Cure Wounds, Detect Magic, Ensnaring Strike,
  Entangle, Fog Cloud, Goodberry, Hunter's Mark and Longstrider: every
  CRPG-relevant level-one Ranger spell.

<a id="docs-ranger-favored-enemy-and-hunters-mark"></a>
### Favored Enemy and Hunter's Mark

- Hunter's Mark is always prepared and not counted. Favored Enemy casts it twice
  without a slot; a Long Rest restores both uses ("Favored Enemy" in the rest
  and combat resources). Each class keeps its own count, so a Paladin / Ranger
  has both Paladin's Smite and Favored Enemy.
- **Hunter's Mark** (Bonus Action, 90 feet, Concentration up to 1 hour):
  every attack-roll hit by the caster on the marked creature deals an extra 1d6
  Force damage, doubled on a critical hit. When the marked creature drops to 0
  Hit Points, **Move Hunter's Mark** (a Bonus Action, no slot) marks another
  creature the caster can see within range. Its Perception and Survival
  Advantage has no use in the game.
- In the game: A cycles to **Hunter's Mark (Favored Enemy)**, **Hunter's Mark**
  (from a slot) or **Move Hunter's Mark**, then click the enemy.
- Adaptation: the free cast is not offered while a living creature still carries
  the Ranger's mark. The party AI marks the first enemy it can, and moves the
  mark when its quarry drops.

<a id="docs-ranger-druidic-warrior"></a>
### Druidic Warrior

- At level two the Fighting Style dropdown also offers **Druidic Warrior**
  instead of a Fighting Style feat: two Druid cantrips, cast with Wisdom, chosen
  on the level-up Spell Choices page ("Druidic Warrior cantrips"). One may be
  replaced with another Druid cantrip on each later Ranger level
  ([Replacing choices](FEATS-GUIDE.md#docs-level-swaps)). It works like the Paladin's
  [Blessed Warrior](FEATS-GUIDE.md#docs-paladin-blessed-warrior), through the same level-up page,
  whose Godot check covers both.
- Verification: `opengold_spell_access_tests` (the offer, Druid cantrips only, a
  Cleric cantrip refused atomically, the profile, save round trip).

<a id="docs-ranger-hunter-level-3"></a>
### Hunter (level 3)

- The Hunter is the SRD's only Ranger subclass, taken automatically at level
  three. **Hunter's Prey** is chosen in the level-up Training dropdown:
  - **Colossus Slayer**: once per turn, a weapon hit deals 1d8 more damage
    (doubled on a critical hit) to a creature already missing Hit Points.
  - **Horde Breaker**: once per turn, after a weapon attack, the A cycle offers
    **Horde Breaker** against a different creature within 5 feet of the first
    target and within the weapon's reach (or range). Adaptation: only the
    turn's first weapon target is excluded, not every creature attacked. The
    party AI uses it whenever it is offered.
- **Hunter's Lore**: marking a creature with Hunter's Mark logs its damage
  Immunities, Resistances and Vulnerabilities (or that it has none).
- After a Short or Long Rest the rest window offers the **Hunter's Prey** as
  its own section, picked like a radio button: Keep current or Apply training
  (rules 0.6.175). After a Long Rest the window shows Weapon Mastery first,
  then the Hunter's Prey; after a Short Rest only the Hunter's Prey. A choice
  left as it was keeps its picks. Verification: `opengold_ranger_spell_tests`
  (`hunters_prey_rest_checks`, including a save with the choice still open).
- Combat checkpoints became `OGCOMBAT 33` (each actor's once-per-turn Hunter's
  Prey state and Horde Breaker's first target).
- Verification: `opengold_ranger_spell_tests` (the level-three choice and an
  unknown option refused, Colossus Slayer against unwounded and wounded
  creatures, Horde Breaker's target rules, once per turn and checkpoint,
  Hunter's Lore with and without the subclass) and `opengold_godot_hunters_mark`
  (attack, then Horde Breaker on the second enemy).

<a id="docs-ranger-ensnaring-strike-and-restrained"></a>
### Ensnaring Strike and Restrained

- **Ensnaring Strike** (Bonus Action right after a weapon hit, Melee or Ranged;
  Concentration up to 1 minute): it appears in the Bonus Action list with the
  smites. The creature hit makes a Strength save (Advantage if Large or larger)
  or is **Restrained**; it takes 1d6 Piercing damage at the start of each of its
  turns. A successful save ends the spell; the slot is spent either way.
- **Escape the vines**: the Restrained creature may spend its Action on a
  Strength (Athletics) check against the spell's DC (a monster uses its
  Strength save bonus); success ends the spell and the caster's Concentration.
  Adaptation: only the creature itself may try, not a creature beside it. The
  AI tries to escape whenever it is caught.
- **Restrained** (shown as a condition): Speed 0, attacks against it have
  Advantage, its attacks have Disadvantage, and its Dexterity saves have
  Disadvantage.
- The smite window now opens on any weapon hit on the caster's own turn and
  records whether it was a Melee hit; Divine and Searing Smite still need one.
  Combat checkpoints became `OGCOMBAT 34`.
- From a level-two slot its vines deal 2d6 (see [Levels 5–15](FEATS-GUIDE.md#docs-ranger-levels-515)).
- Verification: `opengold_ranger_spell_tests` (offered only after a hit, slot
  and Bonus Action, Restrained, checkpoint, turn damage and Speed 0,
  Disadvantage and Advantage, escaping, a longbow hit opening the window) and
  `opengold_godot_ensnaring` (Bonus Action list and Use, English and Spanish).

<a id="docs-ranger-entangle-and-aiming-area-spells"></a>
### Entangle and aiming area spells

- Area spells are aimed as recorded in
  [CLASS-5](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-5-2026-10-05-aiming-area-spells): choose the
  spell in the A cycle, then a left click on a square (or Space or Enter) starts
  aiming; a left click or the arrow keys move the highlighted area, a right
  click, Space, Enter or **Cast spell** casts it there, and Escape cancels
  without spending anything. The preview starts on the nearest enemy in range.
  An open aim is kept in combat checkpoints.
- **Entangle** (Action, 90 feet, Concentration up to 1 minute): a 20-foot square
  (4 by 4 squares, clipped to the battlefield) becomes Difficult Terrain, drawn
  as such on the map. Each creature in it when it is cast, other than the
  caster, makes a Strength save or is Restrained until the spell ends. A
  Restrained creature may use **Escape the vines** (an Athletics check) to free
  itself; the spell goes on for the others. The plants vanish when the caster's
  Concentration ends.
- Combat checkpoints became `OGCOMBAT 35` (the open aim and spell zones).
- Verification: `opengold_ranger_spell_tests` (one aimed offer, the preview,
  moving and cancelling, a checkpoint, casting, the caster spared, Difficult
  Terrain, Concentration ending the plants) and `opengold_godot_entangle`
  (Space, arrows and Escape; hover to aim, left-click to cast and right-click to cancel; English
  and Spanish).

<a id="docs-ranger-fog-cloud"></a>
### Fog Cloud

- **Fog Cloud** (Action, 120 feet, Concentration up to 1 hour), aimed like
  Entangle: a 20-foot-radius sphere of squares, 20 feet more from a level-two
  slot, is Heavily Obscured and drawn grey on the map. Sight into and out of it
  is blocked: spells that need sight (such as Hunter's Mark) and Opportunity
  Attacks cannot cross it, and an attack into, out of or within the fog is made
  as if neither creature could see the other, so Advantage and Disadvantage
  cancel. The fog ends with the caster's Concentration. Combat checkpoints
  become `OGCOMBAT 36`.
- Verification: `opengold_ranger_spell_tests` (aiming and casting, the sphere,
  sight blocked, cancelling modifiers, a checkpoint).

<a id="docs-ranger-goodberry"></a>
### Goodberry

- Cast from the Camp dialog's Cast / Use row only, never in combat
  ([CLASS-6](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-6-2026-10-05-goodberry)): the ten berries are
  eaten at once and the chosen member regains up to 10 Hit Points. It spends a
  level-one slot; a higher slot adds nothing. Verified by
  `opengold_camp_action_tests`.

<a id="docs-ranger-longstrider"></a>
### Longstrider

- Action, touch, 1 hour, no Concentration: the creature's Speed increases by 10
  feet at once (for a Dash too). A level-two slot touches one more creature,
  chosen as for Bless ([CLASS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-2-2026-10-04-choosing-several-targets)).

Verification: `opengold_ranger_spell_tests` (free and slot casts, the mark's
damage, a checkpoint, no free recast while the quarry stands, moving the mark,
Longstrider's Speed), `opengold_spell_access_tests` (Wisdom casting, preparation
counts, Hunter's Mark always prepared and not choosable, slots, Favored Enemy's
pool, the one-spell Long Rest window, save round trip),
`opengold_spell_table_tests` (Ranger probes) and `opengold_godot_hunters_mark`
(A cycle and click, English and Spanish).

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/RANGER.md).

<a id="docs-rogue"></a>
## Rogue

The Rogue (Thief) as the game plays it from level 5 to 15, from SRD 5.2.1
pp. 61–64. Levels 1–4 are in [Sneak Attack](FEATS-GUIDE.md#docs-sneak-attack),
[Cunning Action](FEATS-GUIDE.md#docs-cunning-action), [Rogue attacks](FEATS-GUIDE.md#rogue-attacks) and
[Hide](FEATS-GUIDE.md#docs-hide); the plan is [levels 5–10](PROJECT-REFERENCE.md#levels-5-10), and the facts for
11–15 are in the [inventory](SRD-CONTENT-REFERENCE.md#levels-11-15-inventory).

A Rogue reaches level 15, the game's cap and the Training Hall's limit for
every class ([LEVELS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-2-2026-10-15-level-cap-15)).

| Level | Gains |
| ---: | --- |
| 5 | Cunning Strike, Uncanny Dodge; Sneak Attack 3d6; Proficiency Bonus +3 |
| 6 | Expertise in two more skills |
| 7 | Evasion, Reliable Talent; Sneak Attack 4d6 |
| 8 | A feat or ability points |
| 9 | Thief: Supreme Sneak; Sneak Attack 5d6; Proficiency Bonus +4 |
| 10 | A feat or ability points |
| 11 | Improved Cunning Strike; Sneak Attack 6d6 |
| 12 | A feat or ability points |
| 13 | Thief: Use Magic Device (keeps a wand charge on a 6); Sneak Attack 7d6; Proficiency Bonus +5 |
| 14 | Devious Strikes |
| 15 | Slippery Mind; Sneak Attack 8d6 |

- **Cunning Strike:** when an attack would deal Sneak Attack damage, the A
  cycle offers it with **Trip** (a Large or smaller target makes a Dexterity
  save against 8 + Dexterity modifier + Proficiency Bonus or falls Prone) and
  **Withdraw** (after the attack, half the Speed of free movement that provokes
  nothing), each for one Sneak Attack die. The effect needs the attack to deal
  Sneak Attack damage. **Poison** is offered too while the Rogue carries a
  Poisoner's Kit (#233): the target makes a Constitution save against the same
  DC or is Poisoned for up to a minute, repeating the save at the end of each
  of its turns. Carrying the kit is enough, as the SRD says; there is no tool
  proficiency (DM-1). New Phlan's Rogue's Shop sells the kit
  ([#271](https://github.com/stdarg/OpenGoldBox/issues/271)).
- **Uncanny Dodge:** when an attack hits the Rogue, React halves its damage
  with the Reaction; a Blinded Rogue cannot use it.
- **Expertise (6):** a Training page choice of two proficient skills.
- **Evasion:** against a Dexterity save for half damage, a success takes none
  and a failure half, unless Incapacitated. It counts against spells that last
  (Flaming Sphere, Wall of Thorns, Blade Barrier, Conjure Celestial, Incendiary
  Cloud, Guardian of Faith) and a script's trap too.
- **Reliable Talent:** a d20 below 10 on a check with a proficient skill counts
  as 10: Stealth to hide, Athletics to break free, Medicine to stabilize, and
  the campaign's skill checks. The log says when it applies.
- **Supreme Sneak:** a hidden Thief may choose **Stealth Attack**, a Cunning
  Strike: if it deals Sneak Attack damage, the attack does not end hiding. The
  game has no cover, so it works whenever the Rogue is hidden
  ([HIDE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-hide-1-2026-10-14-finding-hidden-creatures)).
- **Cunning Strike costs:** Trip, Withdraw and Stealth Attack cost one Sneak
  Attack die, Daze two, Obscure three and Knock Out six. An effect is offered
  only when the dice can pay for it.
- **Improved Cunning Strike:** the A cycle also offers each pair of effects
  the dice can pay for, such as "Melee attack (Trip, Withdraw)"
  ([LEVELS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-2-2026-10-15-level-cap-15)). Withdraw's
  move comes after the other effect.
- **Use Magic Device:** a 6 on 1d6 keeps a wand's spent charge (MAGIC-3). No
  item needs attunement (MAGIC-4). The Thief reads any scroll with
  Intelligence; a spell above level 1 first needs an Arcana check, DC 10 + its
  level, or it is lost
  ([MAGIC-6](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-magic-6-2026-10-20-spell-scrolls)).
- **Fast Hands:** uses a wand, the Necklace of Missiles or Dust of
  Disappearance as a Bonus Action
  ([MAGIC-3](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-magic-3-2026-10-19-wands-potions-and-other-charged-items)).
- **Devious Strikes:** **Daze**: a Constitution save, or on its next turn the
  creature does only one of moving, an action or a Bonus Action; the first it
  does takes away the others. **Knock Out**: a Constitution save, or
  Unconscious and Prone for up to a minute, ended by damage, by an ally's
  Action to shake it awake, or by a Constitution save at the end of each of its
  turns. **Obscure**: a Dexterity save, or Blinded until the end of its next
  turn.
- **Slippery Mind:** proficiency in Wisdom and Charisma saves.

Verification: `opengold_rogue_levels_tests` (the campaign to 15, grants,
feats, Expertise, save proficiencies, save and reload,
Trip and Withdraw and their Sneak Attack die, no Cunning Strike without Sneak
Attack, Uncanny Dodge, Evasion against a Dragonborn's breath, Reliable Talent
while hiding, Stealth Attack from hiding, paired effects, Daze, Knock Out and
Obscure with checkpoints).

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/ROGUE.md).

<a id="docs-sage-training"></a>
## Sage fixed training

[#211](https://github.com/stdarg/OpenGoldBox/issues/211) supplies the Sage background's
Arcana and History proficiency grants. Authority:
[SRD 5.2.1 p. 83](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=83).
Each fixed grant records `background:sage` as its source at level 1.

All twelve starting classes receive these grants. The existing Training fixed
section and character sheet list their names, bonuses and sources. No new control
or layout is introduced. Rogue Expertise may select either proficient Sage skill
through its existing eligibility-driven choice group. Proficiency applies once;
Expertise doubles it. The SRD's Calligrapher's Supplies grant was removed with
all tool proficiencies ([DM-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-dm-1-2026-09-30-tools-languages-and-dm-adjudicated-spells)).

Profiles require the fixed package. Campaign saves reconstruct the fixed grants
from the saved Sage background while preserving selected choices, wounds,
resource expenditure and advancement.

The [training tests](../tests/training_tests.cpp) exercise new grants, all-class
creation, Rogue eligibility, modifier totals, invalid grants and canonical
current saves.
The [creation test](../tests/cantrip_view_tests.gd) checks the fixed Training display.

Sage's Magic Initiate (Wizard) is delivered; see [Magic Initiate](FEATS-GUIDE.md#docs-magic-initiate).
Starting gold replaced the equipment packages ([START-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-start-1-2026-10-11-starting-gold-as-the-original-game-gave-it)).

Verification: 40 native/tool checks pass in aggregate after updating nine frozen
migration expectations for the exact owed grants. Eleven affected migration,
profile and spell-continuation tests pass after the final old-version guard.
All 16 Godot runtime checks and seven fixture prerequisites pass. The creation
check verifies fixed Training and final character-sheet text; rendered Training fits
1120×800 and 1920×1080 in English and Spanish. Main/demo extensions build;
745 localization messages validate. New profiles cannot be smuggled into a
checkpoint labeled with an older rules version.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/SAGE-TRAINING.md).

<a id="docs-savage-attacker"></a>
## Savage Attacker

[FT03 / #76](https://github.com/stdarg/OpenGoldBox/issues/76) completes the feat's
combat decisions. Authority: [SRD 5.2.1 p. 87](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=87).
It is a nonrepeatable Origin feat with no additional prerequisite. A weapon hit
can use it once per turn, including another creature's turn. It affects weapon
damage dice; spell damage, an ordinary Unarmed Strike, and fixed Blowgun damage
do not acquire extra dice from the feat.

<a id="docs-savage-attacker-automatic-reroll"></a>
### Automatic reroll

Since [AUTO-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions) (2026-09-30) the feat has no dialog: taking
the higher roll is the only sensible choice. On the first eligible weapon hit
each turn the weapon damage dice are rolled twice and the higher total is kept.
The combat log records it, for example
`Rolf rerolls weapon damage (Savage Attacker): 9 and 10, keeps 10.`, and the
hit line that follows carries the `(Savage Attacker)` marker. This supersedes
the two-stage dialog approved on 2026-09-23 (Q8).

Critical hits double the weapon dice in both sets, with the ability modifier
added once to each total. A Versatile weapon rerolls the die of the grip it was
used with. Sneak Attack dice are rolled once and added to the kept total;
defenses and Temporary HP apply to the final damage once. The attack's Action
or Reaction is spent as usual, and an opportunity hit resolves at once, so the
interrupted movement continues or stops immediately. Enemies with the feat
follow the same rule.

<a id="docs-savage-attacker-grants-and-integration-boundaries"></a>
### Grants and integration boundaries

The existing Soldier background grants the feat to all twelve classes, with
`background:soldier` provenance. The level-up feat selector can acquire
it for every class at its feat levels through its advancement entitlement; preview,
confirmation and campaign reconstruction preserve its source and level.
Duplicate grants and acquisitions reject. The feature/feat foundation remains
the authority for entitlement and repeatability.

A Human may also take it as its Versatile Origin feat (#71). Extra Attack and other features
that add attacks are implemented separately. The once-per-turn spent
flag is already part of combat state; those features must respect it.

<a id="docs-savage-attacker-persistence"></a>
### Persistence

Nothing is pending between the attack roll and damage, so the combat checkpoint
records only the spent once-per-turn flag. Campaign saves preserve all grants,
equipment, wounds, pools and clocks.
Player saving follows [SAVE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-save-1-2026-10-25-save-wherever-exploration-is-idle): wherever exploration is idle, never in combat.

<a id="docs-savage-attacker-verification"></a>
### Verification

`savage_attacker_tests.cpp` checks, with fixed rolls across all twelve classes,
that the higher roll applies at once with the expected RNG use and log line,
critical and lower-reroll cases, Versatile dice, misses and exclusions,
defenses/Temporary HP, opportunity hits (queued and lethal), the once-per-turn
refresh and real advancement grants. The normal party and advancement
walkthroughs exercise acquisition and use through the existing game flow.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/SAVAGE-ATTACKER.md).

<a id="docs-sneak-attack"></a>
## Sneak Attack

Rules 0.6.52 implements #112 through ordinary Rogue levels 1–4, including the
acceptance of #220/#221. See the [frozen batch](FEATS-GUIDE.md#rogue-attacks) for approvals,
verification and Steady Aim demo placement. Thief #115, Hide #219, weapon
mastery #60 and Rogue levels 5–15 are covered in [Rogue](FEATS-GUIDE.md#docs-rogue).

Authority: [SRD 5.2.1](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf),
pp.16 and61–63. The sourced level-one grant is `feature:sneak_attack`.

<a id="docs-sneak-attack-player-behavior"></a>
### Player behavior

Sneak Attack applies automatically to the first eligible weapon hit each turn
([AUTO-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-auto-1-2026-09-30-automatic-choices-with-logging),
superseding the ROGUE-1 dialog). It adds 1d6 at levels1/2 or 2d6 at levels3/4,
one more d6 every two levels after that (8d6 at level 15), and the combat log shows it, for example
`Vex adds Sneak Attack: 2d6 for 7 extra damage.` Misses and ineligible attacks
do not spend it. Each combatant turn resets the allowance, so an opportunity hit
during another turn can use Sneak again. The attack's Action/Reaction is spent
as usual and interrupted movement continues once the hit resolves.

A Finesse or Ranged weapon qualifies with net Advantage, or with a capable ally
within five feet of the target and no net Disadvantage. The ally query excludes
the attacker and Incapacitated allies, without adding sight/reach requirements.
Thrown Dagger and Dart qualify; thrown Handaxe and unarmed/spell attacks do not.
A ranged weapon's unarmed melee fallback does not qualify. Opposed Advantage and
Disadvantage cancel normally.

Criticals double the extra dice. Blowgun's fixed base remains fixed. Savage
Attacker rerolls only the weapon dice; the Sneak dice are rolled once and added
to the kept weapon total. Signed weapon damage and Sneak damage combine before a
single zero floor and same-type resistance calculation.

<a id="docs-sneak-attack-rules-boundary-and-persistence"></a>
### Rules boundary and persistence

Eligibility, rolls, budgets and advancement live in the statically linked SRD
module. Core transports generic commands/state; the UI only shows the log. The
combat checkpoint keeps the once-per-turn flag; nothing is pending between the
attack roll and damage. Unsupported grants or level/profile combinations reject.

<a id="docs-sneak-attack-verification"></a>
### Verification

`tests/rogue_attack_checks.h` (training target) exercises ordinary advancement,
the logged extra dice at each level, critical/canceled rolls, sleeping allies,
thrown weapons, actual opportunity attacks, the once-per-turn limit, separate
Savage rolls (HP loss equals the kept weapon roll plus the Sneak dice),
resistance, checkpoint continuation and campaign/rest/reload. Existing
independent catalog predicates remain in `damage_tests.cpp`.

`rogue_attack_view_tests.gd` exercises the Steady Aim and Cunning Action
controls. `rogue_advancement_view_tests.gd`
uses ordinary campaign level-up controls through level4, Cancel/Confirm, available
ASI controls and save/reload; native comparison verifies the complete resulting
campaign. The advancement note explicitly preserves unavailable Thief/Hide/mastery.
See the batch evidence and coverage record for tested revision and limitations.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/SNEAK-ATTACK.md).

<a id="docs-sorcerer"></a>
## Sorcerer

Levels 1–15 of the SRD 5.2.1 Sorcerer (pp. 64–70). Charisma is the
spellcasting ability; the earlier cantrip work is in
[Sorcerer cantrips](SPELLCASTING-GUIDE.md#sorcerer-cantrips).

<a id="docs-sorcerer-spellcasting-innate-sorcery-and-draconic-sorcery"></a>
### Spellcasting, Innate Sorcery and Draconic Sorcery

- Sorcerers now prepare spells from the Sorcerer list like Clerics: four
  cantrips (five from level 4) and 2/4/6/7 prepared spells at levels 1–4,
  chosen at creation and on gaining a level; a Long Rest changes none. Their
  slots match a Wizard's. The implemented Sorcerer spells through level 2 are
  on the list (Mind Spike included, as the inventory records). On gaining a
  level one cantrip and one spell may be replaced
  ([Replacing choices](FEATS-GUIDE.md#docs-level-swaps)).
- **Sorcerous Burst** (cantrip): a spell attack for 1d8 of a chosen type,
  offered once per type (Acid, Cold, Fire, Lightning, Poison, Psychic,
  Thunder); each 8 rolls another d8, up to the Charisma modifier in extra dice.
- **Innate Sorcery** (level 1, Bonus Action, twice per Long Rest): for a
  minute, +1 to the Sorcerer's spell save DC and Advantage on its spell attack
  rolls. Its uses share the Paladin's Smite store, which no Sorcerer has.
  Every spell save DC now comes from one place, which adds the +1.
- **Draconic Sorcery** (level 3): Draconic Resilience adds 3 Hit Points, and 1
  more per later level, and makes unarmored AC 10 + Dexterity + Charisma;
  Chromatic Orb, Command and Dragon's Breath are always prepared (Alter Self is
  removed by DM-3).
- Level 2's Font of Magic and Metamagic are below.
- Verification: `opengold_sorcerer_tests` (creation's prepared spells,
  Sorcerous Burst per type, no Long Rest preparation, Innate Sorcery's uses and
  Advantage, the Draconic grants, Hit Points and AC, always-prepared spells,
  seven prepared spells at level 4), `opengold_sorcerer_cantrip_tests`.

<a id="docs-sorcerer-font-of-magic-level-2"></a>
### Font of Magic (level 2)

- Sorcery Points equal the Sorcerer level, all back on a Long Rest. They share
  the Lay On Hands store, which no Sorcerer has.
- From the Bonus Action list: **Font of Magic: create a level-1 slot (2
  Sorcery Points)** and, from level 3, **a level-2 slot (3 Sorcery Points)**,
  each a Bonus Action. **A level-1 slot into 1 Sorcery Point** and **a
  level-2 slot into 2 Sorcery Points** take no action and are listed there
  too; they never raise the points past the maximum. Created slots may exceed
  the usual count and vanish on a Long Rest.
- Verification: `opengold_sorcerer_tests` (two points at level 2, creating a
  slot, converting one back, a checkpoint; at level 3 a made level-2 slot and
  one converted back, a Short Rest that restores no points and a Long Rest
  that restores them and removes the made slot).

<a id="docs-sorcerer-metamagic-level-2"></a>
### Metamagic (level 2)

- At level 2 the Sorcerer picks two options (the level-up's Metamagic list).
  In combat, each known option appears in the Bonus Action list as
  **Metamagic: <option> (<cost>)**; choosing it readies the option, costing
  nothing and taking no action, and **Metamagic: cancel** drops it. The next
  spell this turn that the option can change spends the Sorcery Points and
  uses it; a readied option lapses when the turn ends. This follows the
  common CRPG toggle rather than asking during each cast.
- **Careful** (1): allies in the area of a save spell, up to the Charisma
  modifier, succeed and take no half damage (chosen automatically: the allies).
- **Distant** (1): double range, or Touch becomes 30 feet (offers and aiming).
- **Empowered** (1): rerolls the lowest damage dice that are below average, up
  to the Charisma modifier, for spell attacks and save-for-damage spells.
- **Extended** (1): a Concentration spell lasts twice as long, with Advantage
  on the saves to keep it.
- **Heightened** (2): the spell's target, or the first enemy in its area, has
  Disadvantage on every save against it while it lasts: the first one, the
  repeated saves of Blindness, Hold Person, Sleep, Hideous Laughter (also when
  damaged) and Ray of Enfeeblement, and later saves against Moonbeam, Flaming
  Sphere, Heat Metal, Gust of Wind, Grease and Web. The creature carries an
  unseen mark naming the caster and the spell for up to 10 minutes; casting the
  spell again replaces it.
- **Quickened** (2): Action spells are offered as Bonus Actions, including those aimed at any creature (Ray of Frost, Poison Spray).
- **Seeking** (1): a missed spell attack rolls its d20 again, once.
- **Subtle** is not offered: it only removed spell components, which the game
  does not have ([CLASS-11](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-11-2026-10-06-no-spell-components)).
  A Sorcerer who chose it earlier keeps it, without effect.
- **Transmuted** (1): readied with a type (Acid, Cold, Fire, Lightning, Poison
  or Thunder); a spell dealing one of those deals the chosen one instead.
- **Twinned** (1): a spell that takes one more creature from a higher slot
  (Charm Person, for one) takes one more.
- Adaptations ([ADAPT-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-adapt-1-2026-10-14-sorcerer-and-ranger-adaptations-approved)):
  Empowered's rerolls and Careful's allies are chosen for the player. A
  Metamagic option may be replaced on gaining a level
  ([Replacing choices](FEATS-GUIDE.md#docs-level-swaps)).
- The default level-up now fills every training choice it offers.
- Verification: `opengold_sorcerer_tests` (two options at level 2;
  readying and a checkpoint; Quickened's Bonus Action and cost; Seeking's
  reroll; Distant's Touch at 30 feet; Transmuted's Cold; Careful sparing an
  ally; Twinned's second creature; Heightened Sleep's mark through a
  checkpoint and the lower of two d20s on a repeated save).

<a id="docs-sorcerer-levels-515"></a>
### Levels 5–15

The Sorcerer advances to level 15, the cap
([LEVELS-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-1-2026-10-14-levels-510),
[LEVELS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-2-2026-10-15-level-cap-15)).

- **Spellcasting** (SRD 5.2.1 p. 65): the Wizard's slots; prepared spells 9,
  10, 11, 12, 14, 15, 16, 16, 17, 17 and 18 at levels 5–15; a sixth cantrip
  at 10. Every kept Sorcerer spell of levels 3–8 opens with its slot: at 5
  Blink, Counterspell, Dispel Magic, Fear, Fireball, Haste, Hypnotic Pattern,
  Lightning Bolt, Protection from Energy, Sleet Storm, Stinking Cloud and
  Vampiric Touch; at 7 Banishment, Blight, Charm Monster, Confusion, Dimension
  Door, Dominate Beast, Fire Shield, Greater Invisibility, Ice Storm,
  Polymorph, Stoneskin, Vitriolic Sphere and Wall of Fire; at 9 Animate
  Objects, Arcane Hand, Cloudkill, Cone of Cold, Dominate Person, Hold
  Monster, Insect Plague, Telekinesis and Wall of Stone; at 11 Chain
  Lightning, Circle of Death, Disintegrate, Eyebite, Flesh to Stone, Freezing
  Sphere, Globe of Invulnerability, Sunbeam and True Seeing; at 13 Delayed
  Blast Fireball, Finger of Death, Fire Storm, Prismatic Spray and Reverse
  Gravity; at 15 Dominate Monster, Earthquake, Incendiary Cloud, Power Word
  Stun and Sunburst. They work as for the [Wizard](FEATS-GUIDE.md#docs-wizard-levels-515) and
  the [Cleric](FEATS-GUIDE.md#docs-cleric-levels-515). Slow (level 5) works as for the
  Wizard, Teleport too ([TELEPORT-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-teleport-1-2026-10-29-teleport-to-a-maps-central-spot)); the cut spells stay cut.
- **Replacing choices:** on gaining any level up to 15, a cantrip, a spell
  and a Metamagic option may each be replaced
  ([Replacing choices](FEATS-GUIDE.md#docs-level-swaps)); the offers used to stop at level 4.
  The same holds for every class that prepares spells.
- **Sorcerous Restoration** (5): after a Short Rest, the rest's recovery
  choices offer **Sorcerous Restoration: regain N Sorcery Points**, half the
  Sorcerer level rounded down, up to the most it can hold; once per Long Rest.
- **Draconic Spells:** Fear is always prepared from 5, Charm Monster from 7
  and Summon Dragon from 9; Fly, Arcane Eye and Legend Lore are cut.
- **Elemental Affinity** (Draconic 6): a level-up choice of Acid, Cold, Fire,
  Lightning or Poison: Resistance to it, and the Charisma modifier added to the
  damage roll of a Sorcerer's spell of that type (an area spell's one roll; a
  single target's roll; Scorching Ray's first ray to hit). Prismatic Spray's rays and a Breath Weapon take none.
- **Sorcery Incarnate** (7): with no Innate Sorcery use left, **Innate Sorcery
  (2 Sorcery Points)** starts it. While Innate Sorcery is active, a second
  Metamagic option may be readied for the same spell; each that applies is
  spent and paid when the spell is cast.
- **Font of Magic** creates slots up to level 5: level 3 from Sorcerer 5 (5
  Sorcery Points), level 4 from 7 (6) and level 5 from 9 (7); any slot turns
  into Sorcery Points equal to its level.
- **Metamagic** (10): two more options, none already known.
- **Ability Score Improvements** at 8 and 12.
- **Dragon Wings** (Draconic 14): **Dragon Wings**, a Bonus Action, spreads
  wings for an hour: the Sorcerer ignores Difficult Terrain and moves through
  enemies' squares, though it cannot stop in one (LEVELS-3: flight is cut).
  Once per Long Rest, then **Dragon Wings (3 Sorcery Points)**.
- Verification: `opengold_sorcerer_levels_tests` (the campaign to 15,
  prepared counts, the sixth cantrip, each feature's grant, Elemental
  Affinity's and the later Metamagic choices, a new slot level every two
  levels, a level-15 round trip, the Draconic spells, Fireball at 5, Font of
  Magic's level-5 slot both ways, Sorcerous Restoration once per Long Rest,
  two Metamagic options on one Fireball, Dragon Wings).

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/SORCERER.md).

<a id="docs-species"></a>
## Species

The species traits a party member gets from SRD 5.2.1 pp. 83-86, as the game
plays them. [SRD-DECISIONS](SRD-CONTENT-REFERENCE.md#docs-srd-decisions) records the traits that were cut
(Elf Trance's shorter rest, Goliath Large Form, Dragonborn Draconic Flight,
Dwarf Stonecunning, the Forest and Rock Gnome lineages, Tiefling Thaumaturgy and
High Elf Prestidigitation). Trance's other half stays: magic cannot put an Elf
to sleep. Darkvision has no effect, since the game has no dark places
([LIGHT-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-light-1-2026-10-26-no-dark-areas)).

<a id="docs-species-choices-at-creation"></a>
### Choices at creation

The race page lists each species' choices under its description. Each starts
on its first option, so a new character is always complete.

| Species | Choice | Options |
| --- | --- | --- |
| Elf | Elven Lineage | High Elf, Wood Elf (no Drow: [DROW-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-drow-1-2026-10-14-no-drow-lineage-for-now)) |
| Elf | Keen Senses | Insight, Perception or Survival, less a background skill |
| Elf, Tiefling | Spellcasting ability | Intelligence, Wisdom or Charisma |
| High Elf | Cantrip | any Wizard cantrip in the game |
| Tiefling | Fiendish Legacy | Abyssal, Chthonic, Infernal |
| Tiefling, Human | Size | Medium or Small |
| Dragonborn | Draconic Ancestry | the ten dragons |
| Goliath | Giant Ancestry | Cloud, Fire, Frost, Hill, Stone, Storm |
| Human | Skillful | any skill the background does not give |
| Human | Versatile | an Origin feat the background does not give: Skilled (three skills checked below it, apart from the background's and Skillful's), Alert, Magic Initiate (Cleric, Druid or Wizard; spells on the spell page) or Savage Attacker |

The class's skill list then leaves out the skills these choices took
([SKILL-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-skill-1-2026-10-14-no-repeated-skill-picks)). A new
background that gives one of Skilled's skills takes it away, and the creator
refills the choice with the first skill left.

A sheet stores each choice as a grant (`lineage:`, `legacy:`, `size:`,
`skill:`, `dragon:`, `giant:`, `spellcasting_ability:`, `cantrip:`).

- **Small:** a Small Tiefling or Human is Small for the rules that ask.
- **Wood Elf:** Speed 35 feet; Longstrider at level 3.
- **Resistances:** the Fiendish Legacy's (Poison, Necrotic or Fire) and the
  Draconic Ancestry's damage type.

<a id="docs-species-lineage-spells"></a>
### Lineage spells

An Elf's or Tiefling's lineage spells use the chosen spellcasting ability and
are always prepared. The cantrip comes at level 1 (a Tiefling's from its legacy,
the High Elf's chosen Wizard cantrip); the level-1 spell comes at level 3 and
is cast once per Long Rest without a slot (a Tiefling's Hellish Rebuke, Ray of
Sickness or False Life; a High Elf's Detect Magic; a Wood Elf's Longstrider).
A High Elf may change its Wizard cantrip after a Long Rest, in the rest
window ([CLOSE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-close-1-2026-10-29-the-last-srd-choices)).
The level-2 spell comes at level 5 the same way: an Infernal Tiefling's
Darkness, an Abyssal one's Hold Person, a Chthonic one's Ray of Enfeeblement,
a High Elf's Misty Step (a Wood Elf's Pass without Trace is cut, DM-3). A class
with slots may also cast them with a slot. The rest window shows the free cast as "Lineage: {spell}".

<a id="docs-species-breath-weapon"></a>
### Breath Weapon

A Dragonborn replaces the Attack action's attack with a 15-foot Cone or a
30-foot Line 5 feet wide, chosen each time (`breath_weapon_cone`,
`breath_weapon_line`). Each creature in the area makes a Dexterity save against
8 + Constitution modifier + Proficiency Bonus and takes 1d10 damage of the
ancestry's type, or half on a success. It deals 2d10 from level 5 and 3d10
from level 11. With Extra Attack the breath replaces one of the attacks, and
the others are still made; only one attack of each Attack action can be a
breath (#185).

Uses equal the Proficiency Bonus (2 through level 4) and return with a Long
Rest. The spent count is a lasting effect (`trait_uses`), cleared by a Long
Rest like the Orc's Relentless Endurance; the rest window and the combat
resources show "Breath Weapon" with the uses left.

In combat, A cycles to "Breath Weapon (cone)" or "Breath Weapon (line)";
Space or a click starts aiming it, as for an area spell.

<a id="docs-species-giant-ancestry"></a>
### Giant Ancestry

A Goliath's boon has as many uses as the Proficiency Bonus (2 through level
4), back after a Long Rest; the rest window and combat resources show it under
the boon's name. Each use is asked about with the React and Decline buttons,
like Hellish Rebuke, except Cloud's Jaunt.

- **Cloud's Jaunt:** a Bonus Action. A cycles to "Cloud's Jaunt"; it is aimed
  like Misty Step, at an unoccupied square within 30 feet in sight. It is not a
  spell, so it does not end hiding, Invisibility or Sanctuary.
- **Fire's Burn, Frost's Chill, Hill's Tumble:** after the Goliath's attack
  roll hits a creature and damages it without dropping it, React adds 1d10
  Fire damage, or 1d6 Cold damage and Speed 10 feet lower until the start of
  the Goliath's next turn, or knocks a Large or smaller creature Prone (not
  asked when it already is). A Critical Hit doubles the boon's die. A spell
  with several attack rolls, such as Scorching Ray, asks once.
- **Stone's Endurance:** when any damage is about to reach the Goliath, React
  lessens it by 1d12 + Constitution modifier.
- **Storm's Thunder:** when a creature within 60 feet damages the Goliath,
  React deals it 1d8 Thunder damage ([Reactions to damage](RECOVERY-GUIDE.md#docs-reactions)).

The Quick-play AI uses each boon at its first chance.

<a id="docs-species-powerful-build"></a>
### Powerful Build

A Goliath counts as one size larger for its carrying capacity: Strength times
30 pounds instead of 15 ([CARRY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-carry-1-2026-11-05-carrying-capacity-by-weight);
[carrying capacity](CAMPAIGN-GUIDE.md#party-carrying-capacity)). The character sheet lists it
with the other species traits.

<a id="docs-species-saves-against-conditions"></a>
### Saves against conditions

Dwarven Resilience gives Advantage on the saves against Poisoned: Stinking
Cloud, Contagion and its repeated saves, Eyebite's sickness and a Rogue's
Cunning Strike poison with its repeated saves. Fey Ancestry gives Advantage on
the saves against Charmed: Podol Plaza's buccaneer's Enthralling Panache,
monsters' charms, Charm Person and the other charming spells, Hypnotic Pattern,
and the saves that end Dominate and Irresistible Dance. Brave gives Advantage
on the saves against Frightened: Intimidating Presence (the first and the
repeated ones), Fear and Eyebite's panic. A new save against one of those
conditions must check the trait.

<a id="docs-species-naturally-stealthy"></a>
### Naturally Stealthy

A Halfling may [Hide](FEATS-GUIDE.md#docs-hide) when the only thing between it and an enemy is
a creature at least one size larger.

<a id="docs-species-resourceful"></a>
### Resourceful

A Human gains Heroic Inspiration on finishing a Long Rest (a new character has
none yet). It is used without asking on the first failed attack roll, saving
throw or ability check a reroll could save: the d20 is rolled again and the
new roll stands ([HEROIC-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-heroic-1-2026-10-14-heroic-inspiration-without-asking)).
The rest window and combat resources show it.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/SPECIES.md).

<a id="docs-training"></a>
## Skill grants

F02 is split into the [rules/persistence layer (#187)](https://github.com/stdarg/OpenGoldBox/issues/187),
[creation controls (#188)](https://github.com/stdarg/OpenGoldBox/issues/188), and
[completion of missing saved choices (#189)](https://github.com/stdarg/OpenGoldBox/issues/189).
All three layers are now implemented, completing parent [#29](https://github.com/stdarg/OpenGoldBox/issues/29).
The #189 party panel Review Training dialog, which completed training missing
from old saves, was later removed with the [pre-1.0 save cutoff](CAMPAIGN-GUIDE.md#docs-saves-save-versions-and-migration).
Training is selected at creation and level-up, and
[training halls](RECOVERY-GUIDE.md#docs-training-hall) teach skill lessons.

Tool proficiencies and languages were removed on 2026-09-30 as an intentional
SRD exception ([DM-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-dm-1-2026-09-30-tools-languages-and-dm-adjudicated-spells)):
this scripted campaign has no DM to adjudicate them. Skills and Expertise stay.

<a id="docs-training-first-supported-package"></a>
### First supported package

- All eighteen skills have their ordinary governing abilities and derived bonuses.
- All twelve classes choose their starting skills from their SRD lists; see
  [class skill coverage](FEATS-GUIDE.md#docs-class-skills). Rogue chooses four and two proficient skills for
  Expertise.
- Criminal grants Sleight of Hand and Stealth with background sources.
- Partial selections remain explicitly incomplete. Unknown groups/options,
  duplicate selections within a group, excessive selections and Expertise without
  proficiency reject. Both sources of an overlapping class/background proficiency
  persist; overlap supplies no second bonus or automatic replacement choice.

The four supported backgrounds are covered by
[class skills](FEATS-GUIDE.md#docs-class-skills), [background training](FEATS-GUIDE.md#docs-background-training) and
[Sage](FEATS-GUIDE.md#docs-sage-training). Later class proficiency features, feats (including Criminal's Alert)
and higher-level Rogue features came later; starting equipment is bought with gold
([START-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-start-1-2026-10-11-starting-gold-as-the-original-game-gave-it)).
Campaign skill checks are not planned
([SCOPE-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-scope-2-2026-09-30-exploration-halves-and-marginal-features)). A completed training selection means only that
the choices supported by this increment are filled, not that the class is complete.
The project target remains all twelve SRD classes.

The rules follow [SRD 5.2.1](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf),
pp. 8–9 (proficiency and skills), 61–62 (Rogue), 83 (Criminal),
and the Expertise glossary entry. Proficiency contributes once; Expertise doubles
it once. Checks can use the governing ability required by the situation. The
shared query reports the numeric modifier, Expertise, sourced Advantage and all
contributing sources; it does not roll dice, advance time, consume resources or
resolve campaign interactions.

<a id="docs-training-creation-and-presets"></a>
### Creation and presets

The game and legacy demo share a Training step after Class and before Name.
Fixed grants appear above scrollable checkbox groups with selected/required
counts. Every required selection must be complete before Next is enabled.
Standard control states and keyboard focus remain visible; focusing a later
choice scrolls it into view. Expertise offers only currently proficient skills.

Back retains choices. Changing class or background retains legal selections and
removes only choices that become invalid, including dependent Expertise.
Re-selecting a class does not invent cleared choices.
Start over clears all selections. Completed sheets show all eighteen skill bonuses,
proficiency/Expertise and the sources of skill grants.

All 48 presets (four per class) now come with deterministic, complete choices
for the supported training packages. Adding a preset keeps the existing direct
Add to party action; it does not open a training dialog. This follows the user's
approved Training layout and explicit requirement that preset choices be
pre-generated. Opening or loading saved characters does not apply preset
generation.

<a id="docs-training-data-and-validation"></a>
### Data and validation

`CharacterDraft::training` records named choice groups and ordered selections.
`CharacterRules::training_options` supplies valid options and required counts.
The implementation uses the F01 `FeatureGrant` records with `skill:` and
`expertise:` IDs, distinct source IDs and acquisition levels.
`CharacterSheet::training` contains derived skill totals, weapon masteries,
their sources and a completeness flag. Advancement refreshes the derived totals
when an ability modifier changes. `CharacterRules::ability_check` calculates a
check from validated grants and scores rather than trusting cached display totals.

Rules stay in the C++20 SRD library. Core serialization stores the records and
asks the module to validate them; Core does not interpret SRD
skill names, proficiency math or grant prefixes. There is no new runtime or UI stack.

<a id="docs-training-persistence"></a>
### Persistence

The campaign stores the original training selections as well as the acquired
grant records, which must agree on load. Character profile recipes validate grant
entitlements and choices before creating an actor. Loading never generates or
fills training choices, and combat restoration does not manufacture them. See
[saves](CAMPAIGN-GUIDE.md#docs-saves-save-versions-and-migration).

<a id="docs-training-verification"></a>
### Verification

`opengold_training_tests` verifies the Rogue/Criminal package, all ordinary skill
bonuses, source overlap, Expertise eligibility, proficiency-table boundaries,
incomplete selections and invalid choices (including removed tool and language ids). Campaign tests check exact round trips and transactional rejection;
combat tests retain source records and reject forged ones.
Existing advancement, feature-grant, character, party, save and combat regressions
remain required. Creator tests exercise transitions, invalid-choice atomicity,
dependent pruning, restart, and manual/preset party save round trips. All 48
presets are validated, covering all twelve classes.

`tests/training_view_tests.gd` drives the actual game and demo controls with
user-supplied original files. It checks keyboard Space/Tab, focus retention,
scrolling, counts, selection limits, dynamic Expertise, Back, class/background
changes, the sheet and party handoff at the minimum 1120×800 size. The existing
`--character-check` and `--party-check` paths also cover Training, and
`tests/localization_tests.gd` checks Spanish training labels and sources.
Example (replace the original-file path for your installation):

```sh
OPENGOLD_GAME_DIR=/path/to/POOLRAD OPENGOLD_LANG=en godot --headless \
  --path src/OpenGoldBox/godot --script "$PWD/tests/training_view_tests.gd"
```

Omit `--headless` and append `-- --training-capture=/tmp/opengold-training` for rendered captures.

Rules 0.6.15 also persists Orc Adrenaline Rush uses and pending Temporary HP
replacement; see [Temporary HP](RECOVERY-GUIDE.md#temporary-hp).

The Bard instrument, Monk tool, Druid Herbalism Kit and Soldier Gaming Set
proficiencies were delivered earlier (#214–#217) and removed by DM-1.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/TRAINING.md).

<a id="docs-warlock"></a>
## Warlock

Levels 1–15 of the SRD 5.2.1 Warlock (pp. 70–76). Charisma is the spellcasting
ability; the earlier cantrip work is in [Eldritch Blast](SPELLCASTING-GUIDE.md#eldritch-blast) and
[Warlock Poison Spray](SPELLCASTING-GUIDE.md#warlock-poison-spray).

<a id="docs-warlock-pact-magic-hex-hellish-rebuke-and-magical-cunning"></a>
### Pact Magic, Hex, Hellish Rebuke and Magical Cunning

- Warlocks prepare spells from the Warlock list: two cantrips (three from
  level 4; True Strike joins the cantrip choices) and 2/3/4/5 prepared spells.
  A Long Rest changes none. Pact Magic slots are all one level, and all return
  on a Short Rest: one level-1 slot at level 1, two at level 2, then two
  level-2 slots at levels 3–4, which also cast level-1 spells (offered as
  "(level 2 slot)"). The implemented Warlock spells through level 2 are on
  the list. On gaining a level one cantrip, one spell and one invocation may be
  replaced ([Replacing choices](FEATS-GUIDE.md#docs-level-swaps)).
- **Hex** (level 1, Bonus Action, Concentration): the cursed creature takes
  1d6 more Necrotic damage from each of the Warlock's attack-roll hits; once
  it drops, **Move Hex** curses another as a Bonus Action. The chosen
  ability's Disadvantage on checks has no use here.
- **Hellish Rebuke** (level 1, Reaction): when a creature within 60 feet that
  the Warlock sees damages it, play stops: "You are hurt. Cast Hellish Rebuke
  at the attacker, or decline." (React/Decline). The creature makes a
  Dexterity save against 2d10 Fire (3d10 from a level-2 slot), half on a
  success; Evasion helps against it. It is a casting: it ends a Sanctuary or
  Invisibility on the Warlock, and Counterspell can stop it, which spends the Reaction and not the
  slot. An attack asks right after it; a spell or other damage, once the
  command is done ([Reactions to damage](RECOVERY-GUIDE.md#docs-reactions)). Only one spell slot
  may be spent per turn: a Warlock who spent one on its own turn is not asked
  before that turn ends.
- **Magical Cunning** (level 2, once per Long Rest): from the Camp dialog's
  Cast / Use, a one-minute rite restores expended Pact Magic slots, up to half
  the maximum (rounded up). It shares Arcane Recovery's store.
- Eldritch Invocations and the Fiend Patron are below.
- Verification: `opengold_warlock_tests` (one slot and Hex's Bonus Action and
  Necrotic, the Short Rest, Hellish Rebuke's question, checkpoint, save and
  slot, two slots at level 2 and Magical Cunning at camp, once per Long Rest
  and not back after a Short Rest, level-2 slots and
  "(level 2 slot)" casting at level 3, level 4, Hellish Rebuke after Magic
  Missile), `opengold_eldritch_blast_tests`, and `opengold_character_tests`
  (a Warlock made page by page in the ordinary creator gets Pact Magic, its
  invocation, two skills, two cantrips and two spells).

<a id="docs-warlock-eldritch-invocations"></a>
### Eldritch Invocations

- One invocation at creation and two more at level 2 (three through level 4),
  chosen like other training. Level 1 offers Armor of Shadows, Eldritch Mind,
  Pact of the Blade and Pact of the Tome; level 2 adds those with a level-2
  prerequisite.
- **Agonizing Blast**: + Charisma to the chosen cantrip's damage.
- **Repelling Blast**: a hit with the chosen cantrip pushes a Large or smaller
  creature 10 feet away.
- **Eldritch Spear**: the chosen cantrip reaches 30 feet farther per Warlock
  level.
  Each names a damaging Warlock cantrip the Warlock knows (Pact of the Tome's
  count), offered as "Agonizing Blast (Fire Bolt)" and so on, and may be taken
  again for another cantrip. Repelling Blast is offered only for a cantrip with
  an attack roll, the only kind that hits, and Eldritch Spear only for one with
  a range of 10 feet or more. Replacing the cantrip is refused while a blast
  invocation still names it.
- **Armor of Shadows**: an Action casts Mage Armor on the Warlock without a slot.
- **Fiendish Vigor**: an Action casts False Life on the Warlock without a slot,
  for 12 Temporary Hit Points.
- **Eldritch Mind**: Advantage on Constitution saves to keep Concentration.
- **Devil's Sight**: the Warlock sees through magical Darkness, which is now
  its own zone (Fog Cloud still hides everything); it attacks into Darkness
  with Advantage while its target cannot see it.
- **Lessons of the First Ones**: Alert, Savage Attacker, Skilled or
  [Magic Initiate](FEATS-GUIDE.md#docs-magic-initiate) with a list the Warlock does not already
  have; its spells are chosen on the level-up dialog's spell page, and
  Skilled's three skills on a checkbox page after the invocations (or after
  the Replace page, when it replaces another invocation).
- **Pact of the Blade**: the Warlock's melee weapon is its pact weapon:
  proficiency, and Charisma when that is better. Each attack may deal Necrotic,
  Psychic or Radiant damage instead of the weapon's type: A cycles to "Melee
  attack (Necrotic)" and the others. Conjuring the weapon and the bond are not
  modeled.
- **Pact of the Tome** (rules 0.6.172): three cantrips and two level-1 spells
  from any class's list, chosen on the spell page like Magic Initiate's. They
  are always prepared Warlock spells: Charisma, and the Pact Magic slots for
  the level-1 ones, with no free cast. The SRD's ritual requirement is waived
  ([TOME-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-tome-1-2026-10-13-pact-of-the-tome-without-rituals)).
  The book itself is not modeled.
- Not offered: Pact of the Chain and the invocations that only cast removed
  spells (DM-3). An invocation, cantrip or spell can be replaced on gaining a
  level ([Replacing choices](FEATS-GUIDE.md#docs-level-swaps)).
- Verification: `opengold_warlock_tests` (the level-1 options, Armor of
  Shadows, Agonizing and Repelling Blast, Fiendish Vigor, Lessons' Alert,
  Pact of the Blade's attack bonus, Devil's Sight in Darkness; blast
  invocations for each cantrip, Agonizing Blast on Chill Touch, Lessons'
  Skilled and the pact weapon's Radiant damage),
  `opengold_godot_level_up_lab` (Skilled's page after the invocations),
  `opengold_magic_initiate_tests` (Pact of the Tome's choices and casting),
  `opengold_training_tests` (a Warlock's invocation completes Training).

<a id="docs-warlock-the-fiend-patron-level-3"></a>
### The Fiend Patron (level 3)

- **Dark One's Blessing**: when an enemy drops to 0 Hit Points, a Fiend Warlock
  that dropped it, or stands within 10 feet of it, gains Temporary Hit Points
  equal to its Charisma modifier + Warlock level (at least 1). The better
  Temporary Hit Points are kept automatically, as with Heroism, and the log
  says so. Adaptation: the creature acting (or reacting) when the enemy drops
  counts as the one who dropped it.
- **Fiend Spells**: Burning Hands, Command and Scorching Ray are always
  prepared (Suggestion is removed by DM-3); at levels 3–4 the level-1 ones
  are cast with the level-2 Pact Magic slots.
- Verification: `opengold_warlock_tests` (the grants, the always-prepared
  spells, 7 Temporary Hit Points from dropping a weakling, and from an ally
  dropping one 10 feet away but not 15).

<a id="docs-warlock-levels-515"></a>
### Levels 5–15

The Warlock advances to level 15, the cap
([LEVELS-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-1-2026-10-14-levels-510),
[LEVELS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-2-2026-10-15-level-cap-15)).

- **Pact Magic** (SRD 5.2.1 p. 71): two slots of level 3 from 5, level 4 from
  7 and level 5 from 9, all back on a Short Rest; prepared spells 6, 7, 8, 9,
  10 and 10 at levels 5–10; a fourth cantrip at 10. The Warlock's level-3
  spells open at 5 (Counterspell, Dispel Magic, Fear, Hypnotic Pattern, Magic
  Circle, Remove Curse, Vampiric Touch), its level-4 spells at 7 (Banishment,
  Blight, Charm Monster, Dimension Door) and its level-5 spells at 9 (Hold
  Monster, Mislead). The cut ones stay cut.
- **Fiend Spells:** Fireball and Stinking Cloud are always prepared from 5,
  Fire Shield and Wall of Fire from 7, Insect Plague from 9; Geas is cut.
- **Eldritch Invocations:** two more at 5, one more at 7, 9, 12 and 15 (five,
  six, seven, eight and nine in all), chosen on the level-up's checkbox page; one held
  invocation may be replaced on each level-up up to the cap. New ones:
  - **Eldritch Smite** (5, Pact of the Blade): once on each of the Warlock's
    turns, right after a pact weapon hit, **Eldritch Smite (a Pact Magic
    slot)** spends a slot for 1d8 Force damage and 1d8 more per slot level
    (dice doubled on a critical hit); a Huge or smaller creature falls Prone.
  - **Thirsting Blade** (5, Pact of the Blade): Extra Attack when the Attack
    action's first attack is with the pact weapon.
  - **Lifedrinker** (9, Pact of the Blade): once on each of the Warlock's
    turns, right after a pact weapon hit, **Lifedrinker (Necrotic)**,
    **(Psychic)** or **(Radiant)** adds 1d6 of that type; while the Warlock is
    wounded and has Hit Point Dice, the **… spend a Hit Point Die** entries
    also roll one and heal its roll plus the Constitution modifier.
  - **Devouring Blade** (12, Thirsting Blade): three attacks with the pact
    weapon.
  - **Witch Sight** (15): Truesight to 30 feet: Invisible creatures there are
    seen, magical Darkness there hides nothing from the Warlock, and its
    attacks there ignore Blur.
  - **Gift of the Protectors** (9, Pact of the Tome): every party member
    counts as written in the Book of Shadows, which is not modeled (TOME-1,
    LEVELS-5). The first one dropped to 0 Hit Points but not killed outright
    drops to 1 instead; then no one can until the Warlock's Long Rest.
  - Ascendant Step, Gift of the Depths, Investment of the Chain Master,
    Master of Myriad Forms, Whispers of the Grave and Visions of Distant
    Realms stay out with what they need. Gaze of Two Minds is cut: the party
    is always in view
    ([CLOSE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-close-1-2026-10-29-the-last-srd-choices)). One with Shadows is cut:
    battle maps have no light levels (LEVELS-5).
- **Dark One's Own Luck** (Fiend 6): a failed saving throw (Concentration's
  too) that 10 more could pass gains 1d10 without asking, as roll effects do,
  shown with the save; as many times as the Charisma modifier (at least once)
  per Long Rest. Ability checks in fights gain it the same way: Athletics to
  break free, Stealth to hide, Investigation to leave a Maze and the Dispel
  Magic check (#185).
- **Contact Patron** (9) is cut with Contact Other Plane (DM-2).
- **Fiendish Resilience** (Fiend 10): a level-up choice of any damage type but
  Force, resisted from then on; after any rest the rest's training choices
  offer to change it, as the Hunter's Prey's are.
- **Ability Score Improvements** (8, 12).
- **Mystic Arcanum** (11, 13, 15): a level-up choice of one Warlock spell of
  level 6, then 7, then 8 (Circle of Death, Create Undead, Eyebite or True
  Seeing; Finger of Death or Forcecage; Befuddlement, Dominate Monster or
  Power Word Stun), each offered as "<spell> (Mystic Arcanum)" and cast once
  per Long Rest as a Magic action without a slot. A third Pact Magic slot at
  11; prepared spells 11, 11, 12, 12 and 13 at levels 11–15.
- **Hurl Through Hell** (Fiend 14): once on each of the Warlock's turns, right
  after any attack roll of its hits (Eldritch Blast's too), **Hurl Through
  Hell**: the creature makes a Charisma save against the Warlock's spell DC.
  On a failure it takes 8d10 Psychic damage unless it is a Fiend, and is gone
  until the end of the Warlock's next turn, Incapacitated; then it returns to
  its square or the nearest free one. Once per Long Rest, then **Hurl Through
  Hell (a Pact Magic slot)**.
- Verification: `opengold_warlock_levels_tests` (the campaign to 15,
  prepared counts, the fourth cantrip, nine invocations, the Fiend features'
  and Mystic Arcanum's grants, a level-15 round trip, the Fiend Spells, Eldritch Smite's Prone,
  Lifedrinker, Thirsting Blade's second attack, Dark One's Own Luck on a
  Concentration save, Fiendish Resilience after a Short Rest, a Mystic
  Arcanum once per Long Rest, Hurl Through Hell and the return, Devouring
  Blade's three attacks).

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/WARLOCK.md).

<a id="docs-weapon-catalog"></a>
## SRD weapon catalog

[EQ02 / #54](https://github.com/stdarg/OpenGoldBox/issues/54) supplies all **38**
weapons in the [SRD 5.2.1 table, p. 91](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf),
plus the existing plain Wand focus. New entries are Greatclub, Sickle,
Greataxe, Lance, Maul, Rapier, Whip, Blowgun, Hand Crossbow, Heavy Crossbow,
Musket and Pistol. Existing class proficiency rules apply to every entry,
including Rogue Finesse/Light martial weapons and Monk Light martial weapons.

Each definition records weapon category, damage dice/type or fixed damage,
range, reach, hands, Finesse, Light, Heavy, Thrown, Loading, Versatile,
ammunition kind, mastery, weight and cost. Weights use exact quarter-pounds
and costs use copper pieces; the Sling's dash weight is represented as zero.
These catalog prices do not replace original campaign shop prices.
All weapon names and equipment explanations have English, Spanish and French translations.

The existing attack resolver applies ability/proficiency bonuses, damage,
critical hits, range, handedness, Versatile and Heavy requirements. Reach is
kept as data; melee reaches only adjacent squares
([MELEE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-melee-1-2026-10-08-adjacent-only-melee)).
Blowgun deals **1 Piercing damage** on a hit, with no ability modifier and no
damage dice to double on a critical or reroll with Savage Attacker (SRD p. 16).
Its attack roll still uses Dexterity and applicable proficiency.

Catalog metadata does not grant unimplemented property actions. Loading (#56),
Light extra attacks (#59) and mastery actions (#60) were delivered separately;
under the SRD rules there are no starting packages: characters buy their gear
([START-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-start-1-2026-10-11-starting-gold-as-the-original-game-gave-it)). [Ammunition tracking (#57)](FEATS-GUIDE.md#docs-ammunition) was explicitly
declined: ranged ammunition is unlimited. [Thrown inventory (#58)](FEATS-GUIDE.md#thrown-weapons)
remains physical weapon inventory. Lance records its one-handed mounted exception;
actors are unmounted and use two hands, and the mounted Lance rules are not
pursued ([SCOPE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-scope-1-2026-09-30-level-cap-deferrals-and-rare-situations)). Missing
weapon artwork uses the existing fallback; this increment adds no art or UI.

Original campaign conversions and prices remain intact. Type **45** keeps its
Fine Composite Long Bow / SRD Longbow interpretation, as shown by the reviewed
[artwork catalog](../data/art/combat-weapon-options.tsv) and the original ITEMS
weapon profile. A legacy generic type label saying Heavy Crossbow is not proof
that the item should use the newly added SRD definition. New native Heavy
Crossbows have their own `heavy_crossbow` key. Existing shop purchase/equip and
saved original provenance are regression-tested to prevent accidental remapping.

Combat recipes lack original-item provenance and retain their saved weapon and
exact outcome.
Campaign saves are made from the party roster or idle exploration, not during combat; see [saves](CAMPAIGN-GUIDE.md#docs-saves).

[weapon_catalog_tests.cpp](../tests/weapon_catalog_tests.cpp) checks the complete
independent [source table](../tests/fixtures/weapons-srd-5.2.1.tsv), all twelve
classes using all 38 weapons, fixed normal/critical/miss rolls, damage, ranges,
reach, shields, rejected commands, normal purchases and campaign reconstruction.
Long-range limits beyond the 64-cell battlefield are checked as source metadata;
combat checks exercise reachable normal/long-range boundaries. Blowgun tests
include low/high Dexterity, critical hits and Savage Attacker. All nine Heavy
weapons also pass the [threshold suite](../tests/heavy_weapon_tests.cpp), and all
38 use their source damage types in actual immunity tests.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/WEAPON-CATALOG.md).

<a id="docs-wizard"></a>
## Wizard

Milestone [#8](https://github.com/stdarg/OpenGoldBox/issues/8), delivered class by
class ([CLASS-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-1-2026-10-04-finishing-levels-14-for-all-classes)).
SRD 5.2.1 pp. 77–80. The spellbook, preparation and cantrip replacement are
described in [Wizard spell choices](SPELLCASTING-GUIDE.md#wizard-spell-choices).

| Level | Feature | Status |
| --- | --- | --- |
| 1 | Spellcasting, Ritual Adept, Arcane Recovery | Delivered earlier (Ritual Adept removed by DM-1) |
| 2 | Scholar | Delivered earlier ([Scholar](FEATS-GUIDE.md#scholar)) |
| 3 | Wizard Subclass (Evoker) | Delivered (rules 0.6.93); Evocation Savant removed by the 2026-09-30 simplification |
| 4 | Ability Score Improvement | Delivered earlier |
| 5 | Memorize Spell, level-3 spells | Delivered (rules 0.6.217) |
| 6 | Sculpt Spells (Evoker) | Delivered (rules 0.6.217; before, at level 3) |
| 7 | Level-4 spells | Delivered (rules 0.6.218) |
| 8 | Ability Score Improvement | Delivered (rules 0.6.218) |
| 9 | Level-5 spells | Delivered (rules 0.6.220) |
| 10 | Empowered Evocation (Evoker), fifth cantrip | Delivered (rules 0.6.220) |
| 11 | Level-6 spells | Delivered (rules 0.6.221) |
| 12 | Ability Score Improvement | Delivered (rules 0.6.221) |
| 13 | Level-7 spells | Delivered (rules 0.6.222, Simulacrum 0.6.223, Teleport 0.6.259) |
| 14 | Overchannel (Evoker) | Delivered (rules 0.6.222) |
| 15 | Level-8 spells | Delivered (rules 0.6.222) |

<a id="docs-wizard-levels-515"></a>
### Levels 5–15

The Wizard advances to level 15, the cap
([LEVELS-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-1-2026-10-14-levels-510),
[LEVELS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-2-2026-10-15-level-cap-15)).

- **Spellcasting** (SRD 5.2.1 p. 77): level-3 slots from 5 (two, three from
  6), level-4 slots from 7 (one, two from 8), level-5 slots from 9 (one, two
  from 10); prepared spells 9, 10, 11, 12, 14 and 15 at levels 5–10; the
  spellbook gains two spells per level, of
  any level the Wizard has slots for (half its level, rounded up); a fifth
  cantrip at 10.
- **Level-3 spells** (5): Animate Dead, Bestow Curse, Blink, Counterspell,
  Dispel Magic, Fear, Fireball, Haste, Hypnotic Pattern, Lightning Bolt, Magic
  Circle, Protection from Energy, Remove Curse, Sleet Storm, Slow, Stinking
  Cloud, Tiny Hut and Vampiric Touch (below; the shared ones work as for the
  [Cleric](FEATS-GUIDE.md#docs-cleric-the-new-level-3-spells)). Clairvoyance, Fly, Gaseous
  Form, Glyph of Warding, Major Image, Nondetection, Phantom Steed, Sending,
  Speak with Dead, Tongues and Water Breathing are cut.
- **Memorize Spell** (5): when a Short Rest ends (after its Hit Dice), the
  rest's spell window opens, titled Short Rest: the Wizard may change one
  prepared spell for another in its spellbook. Campaign saves keep the
  pending window.
- **Arcane Recovery** restores any expended slots of levels 1 to 5 whose
  levels add up to half the Wizard level, rounded up: at 5 and 6 one level-3
  slot, or a level-2 and a level-1, and so on. The choices beyond the
  original three read "Spell slots of levels 3" or "… of levels 2, 1".
- **Sculpt Spells** moves to level 6, where the SRD puts it; it was given at
  level 3 before. Potent Cantrip stays at 3.
- **Level-4 spells** (7): Banishment, Black Tentacles, Blight, Charm Monster,
  Confusion, Dimension Door, Fire Shield, Greater Invisibility, Ice Storm,
  Phantasmal Killer, Polymorph, Resilient Sphere, Stoneskin, Vitriolic Sphere
  and Wall of Fire, and Conjure Minor Elementals and Faithful Hound (LEVELS-4)
  (below). Arcane Eye, Control Water, Divination, Fabricate,
  Hallucinatory Terrain, Locate Creature, Private Sanctum, Secret Chest and
  Stone Shape are cut.
- **Ability Score Improvement** (8): a feat or ability points.
- **Level-5 spells** (9): Animate Objects, Arcane Hand, Cloudkill, Cone of
  Cold, Conjure Elemental, Dominate Person, Hold Monster, Mislead, Summon
  Dragon, Telekinesis, Wall of Force and Wall of Stone (below). Contact Other
  Plane, Creation, Dream, Geas, Legend Lore, Modify Memory, Passwall, Planar
  Binding, Scrying, Seeming, Telepathic Bond and Teleportation Circle are cut.
- **Empowered Evocation** (Evoker 10): the Intelligence modifier is added to
  the damage roll of a Wizard Evocation spell (Fire Bolt, Fireball, Cone of
  Cold…). Magic Missile's darts, each its own roll, take none; Scorching Ray's
  first ray to hit and Arcane Hand's first fist to hit take it, and no later
  one.
- **A fifth cantrip** (10).
- **Level-6 spells** (11): one level-6 slot; prepared spells 16 at 11 and 12.
  Chain Lightning, Circle of Death, Contingency, Create Undead, Disintegrate,
  Eyebite, Flesh to Stone, Freezing Sphere, Globe of Invulnerability,
  Irresistible Dance, Magic Jar, Sunbeam, True Seeing and Wall of Ice (below;
  the Cleric's are described [there](FEATS-GUIDE.md#docs-cleric-the-level-6-spells)). Arcane
  Gate, Drawmij's Instant Summons, Find the Path, Guards and Wards, Move
  Earth, Programmed Illusion and the like are cut.
- **Ability Score Improvement** (12): a feat or ability points.
- **Level-7 spells** (13): one level-7 slot; prepared spells 17. Arcane
  Sword, Delayed Blast Fireball, Finger of Death, Forcecage, Prismatic Spray,
  Reverse Gravity and Simulacrum (below), and Teleport, cast from the Cast
  menu or the Camp dialog outside fights. Outside Pool of Radiance the
  party can return to a visited square with an open exit and no event on
  maps with an unambiguous script. Pool uses the designated central spot
  of a visited map ([TELEPORT-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-teleport-1-2026-10-29-teleport-to-a-maps-central-spot)).
  Etherealness, Magnificent Mansion, Mirage Arcane, Plane Shift, Project
  Image, Sequester and Symbol are cut.
- **Overchannel** (Evoker 14): **Overchannel (free)** in the turn's menu,
  which takes no action, readies it for the turn; the next Wizard spell that
  deals damage, cast with a level 1–5 slot, deals the most its dice can show
  on the turn it is cast (Magic Missile's darts too; damage on later turns
  is rolled). The first use after a Long Rest is free. After it, the entry
  reads **Overchannel (2d12 Necrotic per slot level to you)**, 3d12 the next
  time and so on: the Wizard takes that damage, ignoring Resistance and
  Immunity, right after the spell.
- **Level-8 spells** (15): one level-8 slot; prepared spells 18 at 14 and 19
  at 15. Antimagic Field, Befuddlement, Dominate Monster, Incendiary Cloud,
  Maze, Mind Blank, Power Word Stun and Sunburst (below; Antimagic Field and
  Sunburst work as for the [Cleric](FEATS-GUIDE.md#docs-cleric-the-level-8-spells)).
  Antipathy/Sympathy, Clone, Control Weather, Demiplane and Telepathy are
  cut.
- Verification: `opengold_wizard_levels_tests` (the campaign's stop at 6,
  prepared counts, level-3 spells in the level-5 spellbook choice, slots, a
  campaign round trip, Memorize Spell's one change and the campaign's Short
  Rest window, Arcane Recovery of a level-3 slot, each level-3 and level-4
  spell, each level-5 spell and its summoned creatures, Sculpt Spells at 6
  and not 5, Empowered Evocation and the fifth cantrip at 10, each level-6,
  level-7 and level-8 spell tested, Overchannel's free first use and the
  damage after it, and Simulacrum's copy, repair price, recasting, campaign
  round trip and melting) and `opengold_wizard_spell_tests`.

<a id="docs-wizard-the-level-3-spells"></a>
#### The level-3 spells

- **Fireball** (Action, 150 feet): a 20-foot-radius Sphere; Dexterity save,
  8d6 Fire, half on a success; 1d6 more for each slot level above 3.
- **Lightning Bolt** (Action): a 100-foot, 5-foot-wide Line from the Wizard;
  Dexterity save, 8d6 Lightning, half on a success; 1d6 more per slot level.
- **Counterspell** (Reaction, 60 feet): when a foe the Wizard can see within
  60 feet casts a spell, the Wizard is asked "A spell is being cast. Cast
  Counterspell or decline." (React/Decline); it spends a level-3 slot or higher and the Reaction, and
  the caster makes a Constitution save against the Wizard's spell DC. On a
  failure the spell dissipates: the caster's action or Bonus Action is spent,
  its slot is not. Shield, Hellish Rebuke and Counterspell itself are castings
  and can be stopped the same way. Sunbeam's later Lines and Dragon's Breath are not castings.
- **Haste** (Action, 30 feet, Concentration up to 1 minute): a willing ally
  the Wizard can see doubles its Speed, gains +2 AC and Advantage on
  Dexterity saves, and on each of its turns a second action for one weapon
  attack, Dash, Disengage, Hide or taking off a shield. A Dash, Disengage or
  Hide uses that action first; an attack uses it once the Action is spent,
  so Extra Attack stays with the Action. When Haste ends, a wave of lethargy
  leaves the creature Incapacitated with a Speed of 0 until the end of its
  next turn.
- **Hypnotic Pattern** (Action, 120 feet, Concentration up to 1 minute): a
  30-foot Cube; each creature in it that can see makes a Wisdom save or is
  Charmed, Incapacitated and at Speed 0 ("Charmed (Hypnotic Pattern)") until
  it takes damage or anyone within 5 feet spends an action on **Shake
  awake**.
- **Fear** (Action, Concentration up to 1 minute): a 30-foot Cone; each
  creature in it makes a Wisdom save or is Frightened ("Frightened (Fear)").
  While it sees the Wizard it can only flee, as Command's Flee does: moves
  away, then Dash. Out of the Wizard's sight at the end of its turn it saves
  again to end it. Dropping what it holds is left out.
- **Sleet Storm** (Action, 150 feet, Concentration up to 1 minute): a
  20-foot-radius area, Heavily Obscured and Difficult Terrain. A creature
  that enters it or starts its turn there makes a Dexterity save, once a
  turn, or falls Prone and loses Concentration.
- **Slow** (Action, 120 feet, Concentration up to 1 minute): a 40-foot Cube.
  Up to six of the Wizard's enemies in it, the nearest to its centre first,
  make a Wisdom save or are slowed ("Slow"): half Speed, -2 to AC and
  Dexterity saves, no Reactions, and on each turn an action or a Bonus
  Action, not both, with one attack if it takes the Attack action. To cast a
  spell, a slowed creature makes a Wisdom save against Slow's DC or the
  spell fails, its slot spent; this replaces the SRD's 25 percent chance
  (LEVELS-1, LEVELS-5). It saves again at the end of each of its turns.
- **Stinking Cloud** (Action, 90 feet, Concentration up to 1 minute): a
  20-foot-radius Sphere, Heavily Obscured. A creature that starts its turn
  in it makes a Constitution save or is Poisoned and takes no action or
  Bonus Action that turn.
- **Vampiric Touch** (Action, Concentration up to 1 minute): a melee spell
  attack for 3d6 Necrotic (1d6 more per slot level above 3); the Wizard
  regains half the damage dealt. On later turns **Vampiric Touch** (a Magic
  action) touches again.
- **Blink** (Action, 1 minute): at the end of each of the Wizard's turns, a
  d6; on 4–6 it slips into the Ethereal Plane, out of reach of everything,
  and returns at the start of its next turn to its square, or the nearest
  free one.
- **Tiny Hut** (camp, the whole party): for 8 hours no rest is interrupted
  (LEVELS-1).

<a id="docs-wizard-the-level-8-spells"></a>
#### The level-8 spells

- **Befuddlement** (Action, 150 feet): an Intelligence save against 10d12
  Psychic, half on a success. A failure also leaves the creature
  **Befuddled**: it can cast no spells and take no Magic actions. It lasts
  until the fight ends (LEVELS-5), or until Heal or **Greater Restoration:
  Befuddlement** ends it.
- **Dominate Monster** (Action, 60 feet, Concentration up to 1 hour): Dominate
  Person for any creature. The creature has Advantage on the save, as it does
  against Dominate Beast and Dominate Person, since it is always being fought.
- **Incendiary Cloud** (Action, 150 feet, Concentration up to 1 minute): a
  20-foot-radius cloud, Heavily Obscured, that works as Cloudkill's fog does:
  a Dexterity save against 10d8 Fire, half on a success, as it appears, when
  it drifts over a creature, when a creature enters it or ends its turn there,
  once per turn; it drifts 10 feet away from the Wizard as the Wizard's turn
  starts.
- **Maze** (Action, 60 feet, Concentration up to 10 minutes): no save; the
  creature is lost in a demiplane, off the battlefield. Each of its turns goes
  to a DC 20 Intelligence (Investigation) check (a monster uses its
  Intelligence save bonus); a success brings it back to its square, or the
  nearest free one, and ends the spell, as the spell's end does.
- **Mind Blank** (Action, Touch, 24 hours): Immunity to Psychic damage; Charm
  Person, Charm Monster, the Dominate spells, Magic Jar, Irresistible Dance
  and Hypnotic Pattern have no effect on the creature. It lasts into later
  fights.
- **Power Word Stun** (Action, 60 feet): no save. A creature with 150 Hit
  Points or fewer is **Stunned**, making a Constitution save at the end of
  each of its turns to end it; one with more cannot move until the start of
  the Wizard's next turn.

<a id="docs-wizard-the-level-7-spells"></a>
#### The level-7 spells

- **Arcane Sword** (Action, 90 feet, Concentration up to 1 minute): a sword
  appears beside a creature and makes a melee spell attack, 4d12 + the
  Intelligence modifier Force on a hit. On the Wizard's later turns, **Arcane
  Sword attack** (a Bonus Action) moves it up to 30 feet and attacks again. It
  is drawn as Spiritual Weapon's force is.
- **Delayed Blast Fireball** (Action, 150 feet, Concentration up to 1
  minute): a bead waits at the aimed square. When the spell ends, by **Burst
  the bead (Delayed Blast Fireball)** (no action), a broken Concentration or
  the Wizard falling, it bursts in a 20-foot-radius Sphere: a Dexterity save
  against 12d6 Fire, half on a success, 1d6 more for each of the Wizard's
  turns it waited and each slot level above 7. Touching or throwing the bead
  is left out.
- **Finger of Death** (Action, 60 feet): a Constitution save against 7d8 + 30
  Necrotic, half on a success. A Humanoid it kills rises as a Zombie at the
  start of the Wizard's next turn, fighting for the Wizard until the fight
  ends (LEVELS-3).
- **Forcecage** (Action, 100 feet, Concentration up to 1 hour): **Forcecage
  (cage)**, a 20-foot square, or **Forcecage (box)**, a 10-foot one, aimed
  like an area. Nothing walks across its edge, in or out. No weapon attack
  crosses a cage's bars, while spells do; nothing at all crosses a box: no
  attack, spell or area. A creature inside that teleports out (Misty Step,
  Dimension Door) first makes a Charisma save, and on a failure the spell is
  wasted. Its ruby dust is free (LEVELS-3).
- **Prismatic Spray** (Action, a 60-foot Cone): each creature makes one
  Dexterity save, then a d8 picks its ray: red, orange, yellow, green or blue
  deal 12d6 Fire, Acid, Lightning, Poison or Cold (half on a success); on a
  failed save, indigo Restrains it, with a Constitution save at the end of
  each of its turns until three successes free it or three failures turn it
  to stone for good, and violet Blinds it until a Wisdom save at the start of
  the Wizard's next turn: a success ends the blindness, a failure sends it to
  another plane, which counts as defeated (LEVELS-1). An 8 strikes with two
  rays, rolling again for each and rerolling 8s.
- **Simulacrum** (camp, twelve hours): **Simulacrum** in the Camp dialog,
  with a member as its target (the Wizard itself, too), makes a copy that
  joins the party in a free NPC position, named "<name>'s simulacrum"
  (LEVELS-3). It has the member's statistics with full spell slots and other
  uses, half its Hit Point maximum (rounded down), and is a Construct. It
  carries nothing: the member's gear is not copied. It gains no levels and
  takes no rests: no Short or Long Rest, Hit Die, Arcane Recovery or healing
  restores anything. **Repair a simulacrum (100 gp per Hit Point)**, the
  Wizard's camp action on it, restores all its Hit Points for that price,
  paid from the party purse; the SRD makes the repair part of the Wizard's
  Long Rest. At 0 Hit Points it melts away and leaves the party after the
  fight. A new casting destroys the Wizard's earlier simulacrum; a
  simulacrum cannot cast the spell. Both NPC positions taken, the spell is
  refused before anything is spent. Twelve hours pass.
- **Reverse Gravity** (Action, 100 feet, Concentration up to 1 minute): each
  creature in a 50-foot-radius circle, the Wizard included, makes a Dexterity
  save; on a failure it falls upward, taking 3d6 Bludgeoning, the PUSH-1
  scale's most, since the cylinder is 100 feet high (LEVELS-3). While it hangs
  there it cannot move, makes and suffers no melee attacks and makes no
  Opportunity Attacks; ranged attacks and spells still reach it. When the
  spell ends it falls back down for another 3d6.

<a id="docs-wizard-the-level-6-spells"></a>
#### The level-6 spells

- **Chain Lightning** (Action, 150 feet): choose a creature, then up to three
  more within 30 feet of it (one more per slot level above 6); each makes a
  Dexterity save against one roll of 10d8 Lightning, half on a success. A
  chosen creature farther from the first is spared.
- **Circle of Death** (Action, 150 feet): a 60-foot-radius Sphere;
  Constitution save, 8d8 Necrotic, half on a success; 2d8 more per slot level
  above 6.
- **Contingency** (camp): one entry per spell and trigger, "Contingency: False
  Life (when a fight starts)"; the triggers are a fight starting, dropping to
  half Hit Points and dropping to 0 (LEVELS-3). It spends a level-6 slot and
  one for the stored spell, any spell of level 5 or lower the Wizard can cast
  on itself with an action and no further choice (False Life, Mage Armor,
  Blur, Haste, Stoneskin, Greater Invisibility, Cure Wounds…). The spell takes
  effect on the Wizard alone, once, and lasts its usual time; a new
  Contingency replaces an old one. It keeps for 10 days. The blow that sets the
  spell off is over before it takes effect, so it calls for no save to keep a
  Concentration the spell begins.
- **Disintegrate** (Action, 60 feet): a Dexterity save or 10d6 + 40 Force (3d6
  more per slot level above 6); a creature it drops to 0 Hit Points turns to
  dust, dead at once, and only Resurrection revives it (LEVELS-3): Revivify,
  Raise Dead and Animate Dead cannot. Objects and a Wall of Force have
  nothing to target it with yet.
- **Eyebite** (Action, Concentration up to 1 minute): one entry per effect on
  a creature within 60 feet: **asleep** (Sleep's Unconscious, ended by damage
  or a shake), **panicked** (Frightened, fleeing the Wizard with the Dash
  action until it stands 60 feet away out of the Wizard's sight) or
  **sickened** (Poisoned), on a failed Wisdom save. On later turns a Magic
  action targets another creature; one that saved is not offered again.
- **Flesh to Stone** (Action, 60 feet, Concentration up to 1 minute): a
  Constitution save or Restrained; a success leaves Speed 0 until the
  Wizard's next turn, and a Construct always succeeds. The Restrained
  creature saves again at the end of each of its turns: three successes end
  the spell, three failures turn it to stone (Petrified: Incapacitated, Speed
  0, Resistance to all damage, failing Strength and Dexterity saves, attacked
  with Advantage). Held for the full minute, the stone lasts until **Greater
  Restoration: Petrified**, and a foe of stone counts as out of the fight.
- **Freezing Sphere** (Action, 300 feet): a 60-foot-radius Sphere;
  Constitution save, 10d6 Cold, half on a success; 1d6 more per slot level
  above 6. Freezing water and keeping the globe for later are left out.
- **Globe of Invulnerability** (Action, Concentration up to 1 minute): a still
  10-foot sphere around where the Wizard stands. A spell of level 5 or lower
  (one more per slot level above 6) cast from outside is not offered against
  a creature inside, and its area spares those inside.
- **Irresistible Dance** (Action, 30 feet, Concentration up to 1 minute): a
  failed Wisdom save sets the creature dancing: Charmed, Speed 0,
  Disadvantage on Dexterity saves and attack rolls, attacked with Advantage;
  **Try to stop dancing** (its action) repeats the save. A success leaves it
  dancing in place (Speed 0) until the end of its next turn.
- **Magic Jar** (Action, 100 feet): a Humanoid that fails a Charisma save is
  possessed: the player controls it as Dominate Person's creature, while the
  Wizard's body lies helpless (Incapacitated, Speed 0) (LEVELS-3). Damage
  lets the host save again, as Dominate does; **Return to your body** (the
  host's Magic action) ends it. If the host dies, the Wizard makes a Charisma
  save against its own spell DC: its soul returns on a success, and it dies
  on a failure. It ends with the fight.
- **Wall of Ice** (Action, 120 feet, Concentration up to 10 minutes): a wall
  100 feet long in any of the four directions, or a ring 20 feet across
  (LEVELS-3), drawn as obstacles; it blocks movement and effects but not
  sight. A creature in its way is pushed to the nearest free square and makes
  a Dexterity save against 10d6 Cold (2d6 more per slot level above 6), half
  on a success. Its sections cannot be attacked, so its frigid air never
  forms.

<a id="docs-wizard-summoned-creatures-levels-4"></a>
#### Summoned creatures (LEVELS-4)

Summon Dragon's spirit, Animate Objects' objects and Mislead's double join the
fight as new combatants on the Wizard's side, right after the Wizard in the
turn order, controlled by the player. Their attacks use the Wizard's spell
attack bonus. They vanish when the Wizard's Concentration ends, when they drop
to 0 Hit Points, and with the fight. The Draconic Spirit wears the icon of
Tyranthraxus, the original's dragon; an Animated Object, the Skeleton's;
Mislead's double, the Wizard's own.

<a id="docs-wizard-the-level-5-spells"></a>
#### The level-5 spells

- **Animate Objects** (Action, Concentration up to 1 minute): as many Medium
  objects as the Intelligence modifier rise in the free squares nearest the
  Wizard (LEVELS-1): AC 15, 10 Hit Points, a Slam for 1d4 + 3 Force (1d4 more
  per slot level above 5).
- **Arcane Hand** (Action, 120 feet, Concentration up to 1 minute): a hand of
  force in a free square. As it appears, and later with a Bonus Action, it
  moves up to 60 feet beside a creature and **Clenched Fist** (a melee spell
  attack, 5d8 Force, 2d8 more per slot level above 5) or **Forceful Hand** (a
  Strength save or a push of 5 feet plus five times the Intelligence
  modifier, away from the hand). The hand cannot be attacked: the game has no
  attacks on objects. Grasping Hand and Interposing Hand stay cut.
- **Cloudkill** (Action, 120 feet, Concentration up to 10 minutes): a
  20-foot-radius fog, Heavily Obscured. A creature in it as it appears, that
  it drifts over, that enters it or ends its turn there makes a Constitution
  save once a turn against 5d8 Poison, half on a success (1d8 more per slot
  level above 5). It drifts 10 feet away from the Wizard at the start of each
  of the Wizard's turns.
- **Cone of Cold** (Action): a 60-foot Cone; Constitution save, 8d8 Cold, half
  on a success; 1d8 more per slot level above 5.
- **Conjure Elemental** (Action, 60 feet, Concentration up to 10 minutes): one
  entry per element: air (Lightning), earth (Thunder), fire (Fire) or water
  (Cold). A Large spirit, two squares by two, drawn as spirits. While it
  holds no one, an enemy that enters its space or starts its turn within 5
  feet of it makes a Dexterity save or takes 8d8 of its type and is
  Restrained; at the start of each of its turns the held creature saves
  again, taking 4d8 on a failure and breaking free on a success. 1d8 more per
  slot level above 5.
- **Dominate Person** (Action, 60 feet, Concentration up to 1 minute):
  Dominate Beast's control (LEVELS-1) for a Humanoid.
- **Hold Monster** (Action, 90 feet, Concentration up to 1 minute): Hold Person
  for any creature; one more creature per slot level above 5.
- **Mislead** (Action, Concentration up to 1 hour): the Wizard turns Invisible
  (until it attacks or casts) and an illusory double appears in the nearest
  free square. The double takes no turns and nothing harms it; a foe's attack
  on it passes through, and foes ignore it after (LEVELS-1). **Move the
  double** (a Magic action) moves it up to twice the Wizard's Speed, beside a
  creature the Wizard can see.
- **Summon Dragon** (Action, 60 feet, Concentration up to 1 hour): one entry
  per type, Acid, Cold, Fire, Lightning or Poison, which is both the spirit's
  breath and the Resistance the Wizard shares. The Draconic Spirit (SRD
  5.2.1 p. 166): AC 14 + the spell's level, 50 Hit Points and 10 more per
  level above 5, Resistance to Acid, Cold, Fire, Lightning and Poison, and as
  many Rends (1d6 + 4 + the level, reach 10 feet) as half the spell's level;
  **Breath Weapon**, once on each of its turns besides its Rends, a 30-foot
  Cone for 2d6, a Dexterity save against the Wizard's spell DC halving it.
  The SRD lets the breath's type and the shared Resistance be chosen apart.
- **Telekinesis** (Action, Concentration up to 10 minutes): pick a Huge or
  smaller creature within 60 feet, then the square it should go to, up to 30
  feet away; a failed Strength save moves it there in a straight line and
  leaves it Restrained until the end of the Wizard's next turn. A wall or a
  creature in the way stops it, with PUSH-1's damage for the distance it
  could not cover. Later, **Telekinesis** (a Magic action, no slot) seizes it
  or another creature again. Objects are left out (LEVELS-1).
- **Wall of Force** (Action, 120 feet, Concentration up to 10 minutes): a wall
  100 feet long in any of the four directions, or a ring 20 feet across
  (LEVELS-3), drawn as obstacles. Nothing passes through it: no movement,
  attack, spell or area. A creature in its line is pushed to the nearest free
  square beside it.
- **Wall of Stone** (Action, 120 feet, Concentration up to 10 minutes): a
  stone wall 100 feet long in any of the four directions; it blocks
  movement, sight and every effect, and leaves out squares a creature stands
  in. Its panels cannot be attacked, and it never becomes permanent: fights
  end long before its 10 minutes.

<a id="docs-wizard-the-level-4-spells"></a>
#### The level-4 spells

- **Conjure Minor Elementals** (Action, Concentration up to 10 minutes): one
  entry per type, Acid, Cold, Fire or Lightning, chosen at the casting
  (LEVELS-4); while it lasts, each of the Wizard's hits on a creature within
  15 feet of it deals 2d8 more of that type (1d8 more per slot level above
  4), and the ground there is Difficult Terrain for its enemies.
- **Faithful Hound** (Action, 30 feet, 8 hours): a phantom watchdog in a free
  square, drawn as a guardian, that nothing harms. At the start of each of
  the Wizard's turns it bites the nearest enemy within 5 feet: a Dexterity
  save against 4d8 Force. **Move Faithful Hound** (a Magic action) moves it
  up to 50 feet, beside an enemy the Wizard can see (LEVELS-4). It lasts the
  fight; its watch over a camp has nothing to act on.
- **Black Tentacles** (Action, 90 feet, Concentration up to 1 minute): a
  20-foot square, Difficult Terrain. A creature in it when it appears, that
  enters it or ends its turn there makes a Strength save, once a turn, or
  takes 3d6 Bludgeoning and is Restrained ("Restrained (Black Tentacles)");
  **Escape the tentacles** spends an action on an Athletics check against the
  spell's DC, as Entangle's vines do.
- **Blight** (Action, 30 feet): a Constitution save against 8d8 Necrotic,
  half on a success; a Plant fails it; 1d8 more per slot level above 4. The
  withering of plants has nothing to act on.
- **Charm Monster** (Action, 30 feet): Charm Person for any creature, one more
  for each slot level above 4.
- **Confusion** (Action, 90 feet, Concentration up to 1 minute): a
  10-foot-radius Sphere (5 feet more per slot level above 4); a Wisdom save
  or Confused: no Bonus Actions or Reactions, and a d10 at the start of each
  turn: on 1 it wanders north, east, south or west as far as its movement
  goes (provoking no Opportunity Attacks); on 2–6 it does nothing; on 7–8 it
  makes one melee attack against a random creature within reach, if any; on
  9–10 it acts as it likes. It saves again at the end of each of its turns.
- **Dimension Door** (Action, 500 feet): the Wizard teleports to any free
  square on the battlefield, seen or not; **Dimension Door with** an ally
  within 5 feet takes that ally too, to the nearest free square. With two
  allies beside it, a click starts the entry of the first; the A cycle lists
  both.
- **Fire Shield** (Action, 10 minutes): **(warm)** gives Resistance to Cold,
  **(chill)** to Fire; a creature within 5 feet that hits the Wizard in melee
  takes 2d8 Fire from the warm shield or 2d8 Cold from the chill one. Its
  light has nothing to act on.
- **Greater Invisibility** (Action, touch, Concentration up to 1 minute): the
  creature is Invisible, and attacking or casting does not end it.
- **Ice Storm** (Action, 300 feet): a 20-foot-radius area; Dexterity save,
  2d10 Bludgeoning and 4d6 Cold, half on a success (1d10 more Bludgeoning per
  slot level above 4); the hail is Difficult Terrain until the end of the
  Wizard's next turn.
- **Phantasmal Killer** (Action, 120 feet, Concentration up to 1 minute): a
  Wisdom save against 4d10 Psychic (1d10 more per slot level above 4); on a
  failure the creature has Disadvantage on attack rolls and saves again at
  the end of each of its turns, taking the damage again on a failure; a
  success, at the casting or later, ends the spell.
- **Polymorph** (Action, 60 feet, Concentration up to 1 hour): a creature the
  Wizard sees makes a Wisdom save or becomes one of the game's Beast forms,
  Wild Shape's (CLASS-10): **Polymorph: Wolf**, Boar, Giant Lizard or Giant
  Snake. It takes the Beast's statistics and attacks, cannot cast spells, and
  gains Temporary Hit Points equal to the Beast's Hit Points (11, 13, 19 and
  13). The spell ends when those are gone or Concentration ends. The forms
  are all Challenge Rating 1/4; the game's stat blocks carry no Challenge
  Rating, so the SRD's limit to a form no stronger than the creature is not
  checked.
- **Resilient Sphere** (Action, 30 feet, Concentration up to 1 minute): a
  Large creature or smaller makes a Dexterity save or is sealed in a sphere.
  Nothing reaches it from outside (attacks, spells, areas), and it reaches
  nothing outside; on its turn it only rolls the sphere, at half Speed, which
  takes its action.
- **Vitriolic Sphere** (Action, 150 feet): a 20-foot-radius Sphere; Dexterity
  save, 10d4 Acid and 5d4 more at the end of its next turn, half the first
  only on a success; 2d4 more initial Acid per slot level above 4.
- **Wall of Fire** (Action, 120 feet, Concentration up to 1 minute): a wall 60
  feet long in any of the four directions, or a ring 20 feet across
  (LEVELS-3), drawn as a wall; each entry names the side that burns
  ("Wall of Fire (vertical, east side burning)", "… (ring, inner side
  burning)"). Each creature in it as it rises makes a Dexterity save against
  5d8 Fire, half on a success. A creature that enters the wall (once a turn)
  or ends its turn in it or within 10 feet on the burning side takes 5d8 Fire.
  1d8 more per slot level above 4. The wall hides the creatures in it, as fog
  does; it does not block sight beyond it.

<a id="docs-wizard-spells"></a>
### Spells

- The first Wizard list in the game: the cantrips Chill Touch, Fire Bolt, Poison
  Spray, Ray of Frost and Shocking Grasp; level 1 Fog Cloud, Longstrider, Magic
  Missile and Protection from Evil and Good; level 2 Blindness, Hold Person and
  Scorching Ray. The shared spells work as described for the
  [Paladin](FEATS-GUIDE.md#docs-paladin-buffs-and-concentration), [Ranger](FEATS-GUIDE.md#docs-ranger) and
  [Cleric](FEATS-GUIDE.md#docs-cleric-hold-person-and-paralyzed).
- Level-up and rest defaults learn and prepare the first available spells, so a
  default Wizard now learns more than Magic Missile.
- The other CRPG-relevant Wizard spells came in later increments (below).

<a id="docs-wizard-burning-hands-thunderwave-and-shatter"></a>
### Burning Hands, Thunderwave and Shatter

- Area spells are aimed as recorded in
  [CLASS-5](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-5-2026-10-05-aiming-area-spells). Cones and
  cubes extend from the caster toward the aimed square.
- **Burning Hands** (level 1, Action): a 15-foot cone (seven squares, those
  within 15 feet and about 30 degrees of the aim); each creature in it makes a
  Dexterity save, 3d6 Fire damage, half on a success (+1d6 from a level-two
  slot).
- **Thunderwave** (level 1, Action): a 15-foot cube with a face against the
  Wizard, on the aimed side (diagonals take the corner); Constitution save, 2d8
  Thunder damage, half on a success, and a failed save also pushes the creature
  10 feet straight away while the way is open (+1d8 from a level-two slot). Its
  sound is not modeled.
- **Shatter** (level 2, Action, 60 feet): a 10-foot-radius sphere; Constitution
  save, 3d8 Thunder damage, half on a success. Its Disadvantage for creatures of
  inorganic material is not modeled.
- The caster is never caught in its own area; allies are, unless an Evoker
  sculpts the spell.
- Walls block areas (SRD 5.2.1 line of effect): a square is in the area only
  if a straight line from the point of origin reaches it, the caster for a
  cone, line or cube, the aimed square for a sphere. A sphere can be centered
  only on a square the caster has a clear line to. Partial cover is not
  modeled.
- Verification: `opengold_wizard_spell_tests` (the cone's seven squares and who
  is hit, the cube and a 10-foot push, the sphere and who is hit, a wall
  cutting a sphere off).

Verification: the Wizard spellbook, preparation and advancement checks in
`opengold_spell_access_tests`, `opengold_advancement_tests`,
`opengold_rules_tests`, `opengold_spell_component_tests`,
`opengold_poison_spray_tests` and `opengold_spell_table_tests` (offer
baseline), and `tests/wizard_choices_view_tests.gd`.

<a id="docs-wizard-evoker-level-3"></a>
### Evoker (level 3)

- The Evoker is the SRD's only Wizard subclass, taken automatically at level
  three.
- **Potent Cantrip**: when a damaging cantrip misses, or its target succeeds on
  the save, the target still takes half the damage, without the cantrip's other
  effects.
- **Sculpt Spells** (level 6): in an Evocation area spell (Burning Hands,
  Thunderwave, Shatter, Fireball) up to 1 + the spell's level allies the
  Evoker can see are spared: they take no damage and no other effect.
  Adaptation: the allies are chosen automatically.
- Verification: `opengold_wizard_spell_tests` (a missed Fire Bolt at levels one
  and three, a saved-against Acid Splash at levels one and three, an ally in
  Burning Hands at levels three and six, and only two of three allies spared). The cantrip
  tests' exact-damage checks no longer pin a level-three miss.

<a id="docs-wizard-mage-armor-false-life-and-expeditious-retreat"></a>
### Mage Armor, False Life and Expeditious Retreat

- **Mage Armor** (level 1, Action, touch, 8 hours): a willing creature wearing
  no armor has base AC 13 + Dexterity modifier (a shield still adds). It is
  offered only on an unarmored character not already warded. Casting it from
  the Camp dialog is not available yet.
- **False Life** (level 1, Action, self): 2d4 + 4 Temporary Hit Points, 5 more
  from a level-two slot; when the Wizard already has some, the usual
  keep-or-replace choice appears.
- **Expeditious Retreat** (level 1, Bonus Action, self, Concentration up to 10
  minutes): the Wizard Dashes at once, and on later turns **Expeditious
  Retreat: Dash** is a Bonus Action.
- Verification: `opengold_wizard_spell_tests` (AC 13 + Dexterity and no second
  cast, 6–12 Temporary Hit Points, the first and a later Dash, a checkpoint).
  The generic spell table probes now also swap a Wizard's book entry.

<a id="docs-wizard-ray-of-sickness-ice-knife-chromatic-orb-and-acid-splash"></a>
### Ray of Sickness, Ice Knife, Chromatic Orb and Acid Splash

- **Ray of Sickness** (level 1, 60 feet): a spell attack for 2d8 Poison; a hit
  leaves the target **Poisoned** (Disadvantage on attack rolls, shown as a
  condition) until the end of the Wizard's next turn. Protection from Poison
  ends it. It also gives ability checks Disadvantage (rules 0.6.246).
- **Ice Knife** (level 1, 60 feet): a spell attack for 1d10 Piercing; hit or
  miss, the target and every creature within 5 feet make a Dexterity save or
  take 2d6 Cold (3d6 from a level-two slot), except those a Resilient Sphere, a
  Forcecage's box, a Globe of Invulnerability or an Antimagic Field walls off.
- **Chromatic Orb** (level 1, 90 feet): a spell attack for 3d8 of the chosen
  type, offered once per type ("Chromatic Orb: Fire" and so on). The leap to
  another creature on matching dice is not modeled.
- **Acid Splash** (cantrip, Wizard and Sorcerer): a 5-foot-radius sphere aimed
  within 60 feet; each creature makes a Dexterity save or takes 1d6 Acid (an
  Evoker's Potent Cantrip deals half on a success). Area cantrips spend no slot.
- Area spells of level two now spend a level-two slot (Shatter and Silence spent
  a level-one slot before).
- Verification: `opengold_wizard_spell_tests` (Poisoned and its Disadvantage,
  the burst on two creatures, six orb entries and a level-one slot, Acid
  Splash's sphere without a slot, Shatter's level-two slot), the Sorcerer's six
  cantrip options.

<a id="docs-wizard-sleep-hideous-laughter-and-color-spray"></a>
### Sleep, Hideous Laughter and Color Spray

- **Sleep** (level 1, 60 feet, Concentration up to 1 minute): aimed like other
  areas, a 5-foot-radius sphere. Each enemy in it (allies are never chosen)
  makes a Wisdom save or is **Incapacitated** while drowsy; at the end of its
  next turn it saves again and on a failure falls **Unconscious** (Prone, Str
  and Dex saves fail, attacks against it have Advantage). Damage, the end of
  Concentration or a companion's **Shake awake** Action (within 5 feet) ends
  it. Elves, Undead and Constructs are unaffected.
- **Hideous Laughter** (level 1, 30 feet, Concentration up to 1 minute): an
  enemy makes a Wisdom save or falls **Prone and Incapacitated**, repeating the
  save at the end of each of its turns and, with Advantage, whenever it takes
  damage. A higher slot takes one more creature for each level above 1.
- **Color Spray** (level 1, 15-foot cone): each creature in the cone makes a
  Constitution save or is **Blinded** until the end of the Wizard's next turn.
- An Incapacitated creature can only end its turn and takes no Reactions. The
  computer wakes its sleeping companions and casts Hideous Laughter at an
  enemy without conditions.
- Verification: `opengold_wizard_spell_tests` (Sleep passes over allies and
  is shaken off, a laughing creature can only end its turn, the cone's Blinded
  creature, checkpoints of both effects).

<a id="docs-wizard-grease-and-web"></a>
### Grease and Web

- **Grease** (level 1, 60 feet, 1 minute, no Concentration): a 10-foot square
  of Difficult Terrain. Each creature in it when it appears, entering it or
  ending its turn in it makes a Dexterity save or falls **Prone**. The grease
  stays when the Wizard's Concentration on another spell ends and vanishes
  after a minute of combat time.
- **Web** (level 2, from Wizard level 3, 60 feet, Concentration): a 20-foot
  cube on the ground of Difficult Terrain. Each creature in it when it appears,
  entering it or starting its turn in it makes a Dexterity save or is
  **Restrained**; **Escape the webs** spends the Action on an Athletics check
  against the spell DC. A creature caught while moving stops where it entered.
  The webs' Light Obscurement, anchoring and burning are not modeled.
- Checkpoints become `OGCOMBAT 38`: each zone records when it ends (0 while
  Concentration holds it).
- Verification: `opengold_wizard_spell_tests` (Grease's square, Prone, a
  checkpoint and its expiry; Web's level-two slot and cube, the save on entry,
  the stop and Escape the webs).

<a id="docs-wizard-shield"></a>
### Shield

- **Shield** (level 1, Reaction): when an attack roll hits a Wizard who has
  Shield prepared, a Reaction and a slot, play stops and the Wizard is asked
  "You are hit. Cast Shield (+5 AC) or decline." The attack total is not shown,
  as at a table where the DM only says the attack hits. **React** casts it:
  +5 AC until the start of the Wizard's next turn, including against the
  triggering attack, which may now miss. Being targeted by Magic Missile asks
  the same way, and a shielded Wizard takes no Magic Missile damage.
- Only one spell slot may be spent per turn, whoever's turn it is: a Wizard
  who spent a slot on its own turn is not asked about Shield before that turn
  ends (an Opportunity Attack as it walks away, for example), but is on the
  next creature's turn.
- A critical hit is not asked about, since +5 AC cannot stop it. A Wizard who
  declines is not asked again during the same command (the later rays of one
  Scorching Ray, for example).
- How it works: the attack sits deep inside the command, so the command is
  undone at the hit, the question is asked, and the answer replays it with the
  same dice. The log shows the attack once, after the answer.
- Computer-controlled casters always cast Shield when asked.
- Checkpoints become `OGCOMBAT 39`: a pending Shield question records the
  asked creature, the command to replay and who has declined.
- Verification: `opengold_wizard_spell_tests` (the question and its
  checkpoint, React's +5 AC and slot with one resolved attack, Decline, and
  Shield blocking Magic Missile).

<a id="docs-wizard-misty-step"></a>
### Misty Step

- **Misty Step** (level 2, from Wizard level 3, Bonus Action):
  chosen from the A cycle, it is aimed like an area spell, but the preview
  starts on the Wizard and only unoccupied squares within 30 feet that the
  Wizard can see (not Heavily Obscured, not walls) can be chosen; Cast is
  unavailable until one is. The Wizard teleports there without provoking
  Opportunity Attacks, keeping the Action.
- Aimed spells may now be Bonus Actions: casting spends the Bonus Action
  instead of the Action.
- Verification: `opengold_wizard_spell_tests` (occupied and out-of-range
  squares refused, the teleport, the Bonus Action and level-two slot, no
  Opportunity Attack).

<a id="docs-wizard-acid-arrow-mind-spike-and-ray-of-enfeeblement"></a>
### Acid Arrow, Mind Spike and Ray of Enfeeblement

- **Acid Arrow** (level 2, 90 feet): a spell attack for 4d4 Acid, and 2d4 Acid
  more at the end of the target's next turn. A miss splashes half the initial
  damage and nothing later.
- **Mind Spike** (level 2, 120 feet, Concentration): a Wisdom
  save against 3d8 Psychic, half on a success. Knowing the target's location
  has no use here yet.
- **Ray of Enfeeblement** (level 2, 60 feet, Concentration): on a failed
  Constitution save the target is **Enfeebled**: Disadvantage on Strength
  saves and on melee weapon attacks (taken as its Strength-based attacks), and
  1d8 less damage on each attack that hits. It repeats the save at the end of
  each of its turns. On a success it still has Disadvantage on its next attack
  roll before the start of the Wizard's next turn. Strength checks and the
  damage of its spells and saves are not reduced yet.
- Fix: single-target save spells with Concentration now start it, so a second
  Hideous Laughter ends the first.
- The computer casts Acid Arrow, Mind Spike and Ray of Enfeeblement.
- Verification: `opengold_wizard_spell_tests` (the hit and the later burn,
  the splash on a miss, Mind Spike's save, both outcomes of the ray and their
  Disadvantage, a checkpoint, Concentration replacing Hideous Laughter).

<a id="docs-wizard-blur-mirror-image-and-magic-weapon"></a>
### Blur, Mirror Image and Magic Weapon

- **Blur** (level 2, self, Concentration up to 1 minute): attack
  rolls against the Wizard have Disadvantage, except from an attacker with
  Truesight: True Seeing, or Witch Sight within 30 feet. No creature in the
  game has Blindsight yet.
- **Mirror Image** (level 2, self, 1 minute): three duplicates, shown as
  "Mirror Image (3 duplicates)". Each hit rolls a d6 per duplicate left; any 3
  or higher and a duplicate takes the hit instead and vanishes. A Blinded
  attacker is not fooled. Shield is asked about before the duplicates roll.
- **Magic Weapon** (level 2, Bonus Action, touch): the creature's weapon
  attacks gain +1 to attack and damage rolls for an hour, +2 from a level-3
  slot and +3 from a level-6 one or higher; casting it again
  ends the earlier one. Adaptation: the bonus follows the creature's weapon
  attacks rather than one particular weapon.
- Verification: `opengold_wizard_spell_tests` (Disadvantage against a blurred
  Wizard, a duplicate taking a hit and its checkpoint, Magic Weapon's Bonus
  Action and +1 to the attack roll).

<a id="docs-wizard-invisibility-see-invisibility-and-darkness"></a>
### Invisibility, See Invisibility and Darkness

- **Invisibility** (level 2, touch, Concentration up to 1 hour): the creature
  is **Invisible**: attack rolls against it have Disadvantage, its own have
  Advantage, spells that need sight cannot target it, and it can leave an
  enemy's reach without an Opportunity Attack. It ends right after the
  creature makes an attack roll (which still has Advantage) or casts a spell.
  The extra targets from higher slots are beyond levels 1-4.
- **See Invisibility** (level 2, self, 1 hour): Invisible creatures are seen as
  if visible.
- **Darkness** (level 2, 60 feet, Concentration up to 10 minutes):
  aimed like other areas, a 15-foot-radius sphere that is Heavily Obscured,
  like Fog Cloud: creatures in it can neither see nor be seen. Casting it on
  an object and dispelling light spells are not modeled.
- Verification: `opengold_wizard_spell_tests` (Disadvantage against and
  Advantage for an Invisible Wizard, no Opportunity Attack, the attack ending
  it; a foe that can't be targeted until See Invisibility; Darkness's sphere
  hiding a creature).

<a id="docs-wizard-flaming-sphere"></a>
### Flaming Sphere

- **Flaming Sphere** (level 2, 60 feet, Concentration up to 1 minute): aimed
  at an unoccupied square (the preview starts beside the nearest enemy), it is
  drawn as an orange ball. Any creature ending its turn within 5 feet makes a
  Dexterity save against 2d6 Fire, half on a success.
- **Roll Flaming Sphere** (Bonus Action on later turns): choose a creature
  within 30 feet of the sphere; it rolls into that creature, which saves at
  once, and stops in the open square beside it. Rolling it to an empty square,
  jumping pits and its light are not modeled.
- Verification: `opengold_wizard_spell_tests` (the open square, the burn at
  the end of a turn, the Bonus Action roll, a checkpoint).

<a id="docs-wizard-knock"></a>
### Knock

- **Knock** (level 2): at a locked door the menu offers
  **Knock** beside Bash and Pick when an active member has it prepared and a
  level-two slot. The first such member casts it, the slot is spent, and the
  door opens: "Wizard casts Knock, and the lock opens." It is never offered in
  combat. The loud knock it makes draws no attention yet, and wizard-locked
  doors (Arcane Lock) are not modeled.
- Rules modules gain `can_cast_exploration_spell` and `cast_exploration_spell`
  for spells cast while exploring.
- Verification: `opengold_wizard_spell_tests` (no Knock without the spell, the
  cast with its level-two slot, never offered in combat).

<a id="docs-wizard-enlargereduce"></a>
### Enlarge/Reduce

- **Enlarge/Reduce** (level 2, 30 feet, Concentration up to 1 minute): offered
  as **Enlarge** on allies (willing, so no save) and **Reduce** on enemies
  (Constitution save), since the other pairings only hurt the caster's side.
  Enlarged: Advantage on Strength saves and 1d4 more damage on weapon hits.
  Reduced: Disadvantage on Strength saves and 1d4 less (not below 1).
  The size change itself, Strength checks and objects are not modeled.
- Verification: `opengold_wizard_spell_tests` (Enlarge without a save and its
  extra damage; Reduce offered only on enemies, its save and lowered damage).

<a id="docs-wizard-true-strike"></a>
### True Strike

- **True Strike** (cantrip, Wizard and Sorcerer): with a melee weapon in hand, **True Strike** and **True Strike
  (Radiant)** are offered against each enemy in reach. The attack uses the
  spellcasting modifier for its attack and damage rolls and deals the weapon's
  type or Radiant damage. It is a cantrip choice at creation (Sorcerers now
  have seven options). Ranged weapons are not supported yet; the extra Radiant
  damage from level 5 is in [cantrip damage by level](SPELLCASTING-GUIDE.md#docs-spell-slots-cantrip-damage-by-level).
- Verification: `opengold_wizard_spell_tests` (no weapon, no True Strike; both
  damage types against a Radiant-immune target), `opengold_sorcerer_cantrip_tests`.

<a id="docs-wizard-dragons-breath"></a>
### Dragon's Breath

- **Dragon's Breath** (level 2, Bonus Action, touch, Concentration up to 1
  minute): offered once per type ("Dragon's Breath: Fire" and so on: Acid,
  Cold, Fire, Lightning, Poison) on an ally within 5 feet, including the
  Wizard. While it lasts, that creature has **Exhale (Dragon's Breath)** as an
  Action, aimed like Burning Hands: a 15-foot cone where each creature makes a
  Dexterity save against the Wizard's spell DC, taking 3d6 of the chosen type,
  half on a success.
- Verification: `opengold_wizard_spell_tests` (five options, the Bonus Action,
  the ally's exhale and its saves).

<a id="docs-wizard-charm-person"></a>
### Charm Person

- **Charm Person** (level 1, 30 feet, 1 hour): a Humanoid makes a Wisdom save,
  with Advantage because the Wizard's side is fighting it (always, in combat),
  or is **Charmed** by the Wizard: it is offered no attack, spell or other
  command against the Wizard and makes no Opportunity Attack against the
  Wizard, though it may still fight the Wizard's allies. From a level-two slot
  two creatures are chosen, as with other multi-creature spells.
- Adaptation: any damage ends the charm, not only damage from the Wizard's
  side (in practice the same, since a creature's allies rarely harm it).
  Social Advantage outside combat has no use yet.
- Verification: `opengold_wizard_spell_tests` (the save, no command against
  the charmer, attacks on others, damage ending it, two targets from a
  level-two slot).

<a id="docs-wizard-gust-of-wind"></a>
### Gust of Wind

- **Gust of Wind** (level 2, Concentration up to 1 minute): aimed from the
  Wizard like Burning Hands, a Line 60 feet long and two squares (10 feet)
  wide. Each creature in it makes a Strength save or is pushed 15 feet away
  from the Wizard; a creature ending its turn in the line saves again.
- Adaptations: the line stays where it was cast; its squares are Difficult
  Terrain for all movement (the wind only slows movement toward the caster);
  changing its direction as a Bonus Action and its effects on gas and flames
  are not modeled.
- Verification: `opengold_wizard_spell_tests` (the line's squares, saves only
  in it, the push, the save at the end of a turn).

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/WIZARD.md).
