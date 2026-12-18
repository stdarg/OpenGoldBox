# Spellcasting implementation reference

[Documentation index](../README.md#documentation)

Spell behavior, controls and persistence notes consolidated from the original delivery documents. Level-four scopes and numbered rules versions identify the implementation baseline. Current progression through level 15 is described by [spell slots](SPELLCASTING-GUIDE.md#docs-spell-slots), the class pages and [coverage](RECOVERY-GUIDE.md#docs-srd-coverage); [decisions](SRD-CONTENT-REFERENCE.md#docs-srd-decisions) supersedes earlier proposals. Spells have [no components](SPELLCASTING-GUIDE.md#docs-spell-components).

## Contents

- [Wizard learning and preparation](#wizard-spell-choices)
- [Arcane Recovery](#arcane-recovery)
- [Chill Touch](#chill-touch)
- [Cleric Preparation](#cleric-preparation)
- [Eldritch Blast](#eldritch-blast)
- [Fire Bolt](#fire-bolt)
- [Healing Spells](#healing-spells)
- [Poison Spray](#poison-spray)
- [Ray Of Frost](#ray-of-frost)
- [Sacred Flame](#sacred-flame)
- [Shocking Grasp](#shocking-grasp)
- [Sorcerer Cantrips](#sorcerer-cantrips)
- [Warlock Poison Spray](#warlock-poison-spray)
- [Spell Access](#spell-access)


<a id="wizard-spell-choices"></a>
## Wizard learning and preparation

<a id="wizard-spell-choices-approved-layoutcontrol-behavior"></a>
### Approved layout/control behavior

WIZCHOICE-1/2/3 approved by the user on 2026-09-25.

WIZCHOICE-1: Reuse the creator's Spell Choices page with separate scrollable,
counted groups for cantrips, new spellbook entries and preparation. At Wizard
level-up use the existing level/feat/Scholar page followed by a Spell Choices
page in the same window; Back retains edits and final Confirm commits the
whole advancement. Earlier knowledge stays locked; preparation at level-up keeps existing selections and adds spells up to the
attained preparation count. Presets receive pre-generated supported choices;
unsupported catalog choices stay pending instead of shrinking SRD counts.

WIZCHOICE-2: A party panel Spellbook dialog that completed Wizard knowledge
missing from old saves. It was later removed with the pre-1.0 save cutoff; see
[saves](CAMPAIGN-GUIDE.md#docs-saves-save-versions-and-migration). Wizard spells are learned only at
creation and level-up.

WIZCHOICE-3: After a completed Long Rest, present each eligible Wizard's centered
700x700 spell dialog before exploration/encounter continuation. It offers the
prepared-spell checkbox list and optional Replace/With cantrip dropdowns.
Apply commits once; Keep current declines. Choices are limited to known book
spells/current Wizard cantrips, with counts and keyboard access. Canceled or
interrupted rests and Short Rests grant no preparation/replacement entitlement.


<a id="wizard-spell-choices-implementation"></a>
### Implementation

The static SRD library offers eligible choices and validates their sources,
acquisition levels, counts, preparation and replacement. Core records independent
starting choices, independent advancement learning, and a chronological list of
subsequent spell edits at the character's attained level. Rebuilding a character
interleaves those edits with advancement.
This preserves preparation changes made before later level-ups.

Campaign saves store independent spell choices/history and any pending
completed-rest choice window. Advancing a Wizard requires explicit spell-learning
choices. The profile records cantrip replacement provenance. A replacement
retains its original entitlement level and records its actual learning level.

Only a completed, individually eligible Long Rest creates the generic Core
choice window. Each member may apply or decline once. Time advancement, combat
and party edits wait until it is resolved. Saving the campaign internally retains
the exact pending window; no player combat-save controls were added. Applying
spell choices changes neither vitals nor equipment, expenditure or RNG.

The initial delivery used a small spell catalog. Current spell and class coverage is recorded in [Wizard](FEATS-GUIDE.md#docs-wizard), [the content reference](SRD-CONTENT-REFERENCE.md), and [coverage](RECOVERY-GUIDE.md#docs-srd-coverage). The historical source preserves the initial catalog and exclusions.

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/4821caa349e37b1f0c1231f1fe2b5b170ec2ea63/docs/DOCUMENTATION-HISTORY.md#wizard-spell-choices).

<a id="arcane-recovery"></a>
## Arcane Recovery

<a id="arcane-recovery-delivered-outcome"></a>
### Delivered outcome

Arcane Recovery works through Wizard level 15, the game's cap. After a
completed Short Rest, an eligible Wizard selects expended slots from the shared
recovery dropdown and presses **Recover slots**. A nonempty recovery spends one
use, restored by a Long Rest; **Finish** without using it preserves the use.
Land Druid Natural Recovery and Sorcerous Restoration also use this recovery
interface when granted. The original level-1–4 delivery at `642c7a1` is retained
in the historical verification link below, not a current level limit.

<a id="arcane-recovery-rules-and-architecture"></a>
### Rules and architecture

[SRD 5.2.1, printed page 78](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf):
level-one Wizard feature; on finishing a Short Rest, choose expended slots with
combined levels at most half Wizard level rounded up, never level six or higher;
one use per Long Rest. Levels 1–2 can recover one level-one slot;
levels 3–4 can recover one/two level-one slots or one level-two slot. The budget
continues to increase through Wizard level 15 (eight slot levels), while each
recovered slot remains at level five or below. Choosing
less than the available budget still consumes the use.

The statically linked SRD library owns fixed grant provenance, eligibility,
legal opaque choice IDs, slot arithmetic, resource capacity/recharge and encoded
continuation. Core validates the completed-rest ticket and member eligibility,
then commits an owned candidate party state atomically. Core contains no Wizard
or spell-slot arithmetic. Godot displays rules-provided options and submits the
chosen ID; both applications use `rolf_tour_rest.cpp`.

The shared recovery row appears in the completed Short Rest window for an
eligible member with a recovery resource. The rules module supplies the legal
allocations; an empty list or spent use disables recovery controls. Standard
Godot controls preserve keyboard access; the result states
what was restored. Existing camp/inn saves retain both unused eligibility and
committed expenditure. There are no combat saving controls.

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/4821caa349e37b1f0c1231f1fe2b5b170ec2ea63/docs/DOCUMENTATION-HISTORY.md#arcane-recovery).

<a id="chill-touch"></a>
## Chill Touch

<a id="chill-touch-fixed-player-outcome"></a>
### Fixed player outcome

Add the spell to the existing Wizard/Sorcerer/Warlock Spell Choices and Spell/Cast
path, using their real grants, counts and Intelligence/Charisma. Old selections
stay unchanged; no unsolicited spell assignment. Preserve blinded/prone/cover,
critical hits, source/target legality, action budget,
slots, failed-command atomicity and deterministic continuation.

Apply sourced, nonstacking healing prevention with exact end-of-next-caster-turn
expiry, including dead/skipped caster turns and campaign handoff. All actual HP
recovery paths must respect the effect; Temporary HP is not HP recovery. Preserve
wounds/resources. Test simultaneous effect/recovery boundaries,
multiple casters, immunity/zero resolved damage, natural death-save recovery,
spell/Second Wind healing, campaign time, rest and script healing.

The existing shared controls are approved by Q18 (fixed additions need no new
layout question), with class access patterns Q12/Q26/Q27. No new dialog or
control. Render existing choices/status in English and Spanish at both sizes. The shared
creator is used by game/demo; combat Spell/Cast is main-game only, as explicitly
recorded in [shared cantrip controls](#docs-cantrip-controls). The demo's combat launcher now opens the game's own combat screen.
Creature combat casting uses the existing targeting system. Magic Initiate,
Pact of the Tome, the High Elf, the Chthonic Tiefling and the class progression
to level 15 came later, which completed the spell
([SPELL-INVENTORY](SRD-CONTENT-REFERENCE.md#spell-inventory)); object targeting was dropped
(SCOPE-2).


<a id="chill-touch-simplify-1-2026-09-30"></a>
### SIMPLIFY-1 (2026-09-30)

Under [SIMPLIFY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-simplify-1-2026-09-30-tabletop-time-and-body-simulation)
a dying character outside combat no longer rolls every six seconds: its
remaining death saves resolve the moment campaign time passes, and after a won
fight they resolve at once in the combat log. While Chill Touch prevents
healing, a natural 20 counts only as a success. The 5999/6000/6001 ms campaign
boundary above no longer applies; `death_saves_outside_combat` in
`opengold_chill_touch_tests` covers the new behavior, including save/load and
time partitions. In-combat healing prevention and turn-entry death saves are
unchanged. Q40's deferral still governs a Stable deadline reached while
prevention lasts; in exploration it is moot because Chill Touch expires within
seconds, long before any 1d4-hour deadline.

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/4821caa349e37b1f0c1231f1fe2b5b170ec2ea63/docs/DOCUMENTATION-HISTORY.md#chill-touch).

<a id="cleric-preparation"></a>
## Cleric Preparation

<a id="cleric-preparation-rules"></a>
### Rules

| Cleric level | Cantrips | Prepared spells | Highest slot |
| --- | --- | --- | --- |
| 1 | 3 (4 for a Thaumaturge) | 4 | 1 |
| 2 | 3 (4) | 5 | 1 |
| 3 | 3 (4) | 6 | 2 |
| 4 | 4 (5) | 7 | 2 |

- **Preparation** is from the whole Cleric list, any spell of a level for
  which the Cleric has slots. There is no spellbook. The implemented Cleric
  spells are Bane, Bless, Command, Cure Wounds, Detect Magic, Guiding Bolt,
  Healing Word, Inflict Wounds, Protection from Evil and Good, Sanctuary and
  Shield of Faith (level 1) and Aid, Blindness/Deafness's blindness option,
  Find Traps, Hold Person, Lesser Restoration, Prayer of Healing, Protection
  from Poison, Silence, Snake Charm, Spiritual Weapon and Warding Bond (level 2);
  higher levels are in [Cleric](FEATS-GUIDE.md#docs-cleric). Find Traps and
  Snake Charm are not SRD spells: they are stand-ins for the original's
  ([MAGIC-6](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-magic-6-2026-10-20-spell-scrolls)).
- **Changing preparation:** creation chooses the first list. Gaining a level
  keeps the earlier list and adds to it. After a completed Long Rest the whole
  list may be changed, once per rest, through the shared spell window.
- **Cantrips:** four Cleric cantrips are implemented: Sacred Flame, Spare the
  Dying, Resistance and Guidance
  ([GUIDE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-guide-1-2026-10-12-guidance-restored)).
  That covers a Cleric's choices through level 9, except a Thaumaturge's fifth
  from level 4. A Cleric is owed five from level 10, so from then every Cleric
  has one cantrip choice pending, a Thaumaturge two. The level-four cantrip is
  a learning group at level-up.
  Replacing a cantrip on gaining a Cleric level is offered when another Cleric
  cantrip is available ([Replacing choices](FEATS-GUIDE.md#docs-level-swaps)); it is not
  offered at a Long Rest.
- **Divine Order** (level 1, required):
  - Protector: training with Martial weapons and Heavy armor. Weapon
    proficiency, armor penalties and the shield bonus read this grant.
  - Thaumaturge: one extra Cleric cantrip, and Wisdom modifier (minimum +1)
    added to Intelligence (Arcana or Religion) checks.
- A Cleric no longer knows Cure Wounds implicitly; it casts what it prepared.


<a id="cleric-preparation-interface"></a>
### Interface

- **Training step:** "Divine Order" radio buttons, sorted first like Fighting Style.
- **Spell Choices step:** the Cleric cantrip group, then "Prepared spells
  (n / 4)". Next stays disabled until every available spell is prepared.
- **Level up:** a second page with the prepared group. Earlier preparations are
  locked; at level four the cantrip group appears, pending.
- **Long Rest:** the window is titled "Prepared spells", lists known cantrips
  and prepared spells, and hides the cantrip replacement row.
- The character sheet reports "Pending Cleric choices: {cantrips} cantrips,
  {prepared} prepared spells."


<a id="cleric-preparation-persistence"></a>
### Persistence

The Divine Order is a training grant; prepared spells are the character's
prepared list. Both replay through creation and advancement history, and the
character profile records the cantrips and prepared spells. Campaign compatibility
is governed by the outer save version and supported readers, not by matching the
old feature-delivery rules version. See [save compatibility](CAMPAIGN-GUIDE.md#docs-saves-save-versions-and-migration).

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/4821caa349e37b1f0c1231f1fe2b5b170ec2ea63/docs/DOCUMENTATION-HISTORY.md#cleric-preparation).

<a id="eldritch-blast"></a>
## Eldritch Blast

Rules 0.6.37 delivers [#224](https://github.com/stdarg/OpenGoldBox/issues/224), a
bounded child of [Pact Magic #160](https://github.com/stdarg/OpenGoldBox/issues/160)
and [Eldritch Blast #204](https://github.com/stdarg/OpenGoldBox/issues/204).
Authority: [SRD 5.2.1, pp. 71 and 127](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf).

The approved Q26 Spell Choices step exposes Eldritch Blast to level-one Warlocks.
The grant records `class:warlock:pact_magic`, level one and cantrip access. The
rules validate class, source, acquisition level, uniqueness and selected casting
spells. Rules 0.6.37 exposed one of two owed cantrips.
[Warlock Poison Spray](SPELLCASTING-GUIDE.md#warlock-poison-spray) now makes both available.
Presets select the supported cantrip in advance.
This delivers only the cantrip portion of Pact Magic, not slots or preparation.

The existing Spell dropdown and Cast button perform a Charisma-based ranged
spell attack against a living creature within 120 feet, including allies/self.
A hit deals 1d10 Force damage; criticals double dice. Shared attack modifiers,
typed defenses, line of effect and armor training apply.
The Magic action is spent; movement, Bonus Action, Reaction and resources remain.
Spells have no components
([CLASS-11](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-11-2026-10-06-no-spell-components)).

Profile recipes permit the sourced cantrip. No player combat-save controls exist.

Evidence: [native rules and persistence](../tests/eldritch_blast_tests.cpp),
[creation controls](../tests/warlock_cantrip_view_tests.gd), and
[combat controls](../tests/eldritch_view_tests.gd). Native checks independently
assert Charisma rather than Intelligence, hit/miss/critical damage, Force
resistance/vulnerability/immunity, range boundaries, occupied hands, armor,
allies, unconscious targets, atomic rejection, PC/NPC campaign handoff,
Short/Long Rest save/reload and deterministic internal continuation.


<a id="eldritch-blast-levels-1-to-4"></a>
### Levels 1 to 4

`eldritch_blast_tests` checks every level from 1 to 4 (2026-10-13). Each
Warlock is advanced with its ordinary level-up choices, so from level 2 it
casts with Agonizing Blast, which adds its Charisma modifier to a hit's damage
(not doubled on a critical). The checks cover the attack bonus, hit, miss and
critical damage, Force resistance, vulnerability and immunity, atomic
rejection, PC and NPC campaign handoff, and Short/Long Rest save and reload at
every level. One beam is fired through level 4; more beams come at level 5
([#176](https://github.com/stdarg/OpenGoldBox/issues/176)–178). Agonizing Blast
and Repelling Blast are also checked in `opengold_warlock_tests`
([Warlock](FEATS-GUIDE.md#docs-warlock)).

Eldritch Blast is on the Warlock's list only, so the Warlock is its one class
route, casting with Charisma. Pact of the Tome, which can take any cantrip,
came with [#161](https://github.com/stdarg/OpenGoldBox/issues/161); see [Warlock](FEATS-GUIDE.md#docs-warlock).

Objects are not targets: object targeting was dropped
([SCOPE-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-scope-2-2026-09-30-exploration-halves-and-marginal-features);
[#225](https://github.com/stdarg/OpenGoldBox/issues/225) closed as not planned).

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/4821caa349e37b1f0c1231f1fe2b5b170ec2ea63/docs/DOCUMENTATION-HISTORY.md#eldritch-blast).

<a id="fire-bolt"></a>
## Fire Bolt

<a id="fire-bolt-the-spell"></a>
### The spell

An Action: a ranged spell attack against a creature within 120 feet that the
caster has a clear line to. A hit deals 1d10 Fire damage; a critical hit
doubles the die. Fire resistance, vulnerability and immunity apply. Like the
other attack cantrips, it may target any creature, an ally or the caster
included (rules 0.6.160; it used to target enemies only). A Sorcerer's
Quickened Spell casts it as a Bonus Action.

Not in the game: objects as targets and setting objects alight, both dropped
([SCOPE-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-scope-2-2026-09-30-exploration-halves-and-marginal-features)).
Spells have no components
([CLASS-11](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-11-2026-10-06-no-spell-components)). The
damage grows at character levels 5, 11 and 17
([#176](https://github.com/stdarg/OpenGoldBox/issues/176)–178).


<a id="fire-bolt-routes"></a>
### Routes

| Route | Ability | Evidence |
| --- | --- | --- |
| Wizard | Intelligence | `opengold_rules_tests`, `opengold_spell_access_tests` |
| Sorcerer | Charisma | `opengold_sorcerer_cantrip_tests`, `opengold_sorcerer_tests` |
| Arid Land Druid, level 3, always prepared | Wisdom | `opengold_druid_tests` |
| Magic Initiate (Wizard list) | The feat's ability | `opengold_magic_initiate_tests` |

High Elf
([#67](https://github.com/stdarg/OpenGoldBox/issues/67)), Infernal Tiefling
([#73](https://github.com/stdarg/OpenGoldBox/issues/73)) and Pact of the Tome
([#161](https://github.com/stdarg/OpenGoldBox/issues/161)) also offer it.

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/4821caa349e37b1f0c1231f1fe2b5b170ec2ea63/docs/DOCUMENTATION-HISTORY.md#fire-bolt).

<a id="healing-spells"></a>
## Healing Spells

<a id="healing-spells-the-spells"></a>
### The spells

| | Cure Wounds | Healing Word |
| --- | --- | --- |
| Casting | Action | Bonus Action |
| Range | Touch (an adjacent creature or the caster) | 60 feet, a creature the caster can see |
| Level-1 slot | 2d8 + casting ability modifier | 2d4 + casting ability modifier |
| Level-2 slot | 4d8 + modifier | 4d4 + modifier |

Healing raises an unconscious creature, which stays Prone, and is capped at the
creature's Hit Point maximum. Effects that prevent healing, such as Chill Touch,
stop it. Spells have no components
([CLASS-11](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-11-2026-10-06-no-spell-components)), so full
hands, a shield or silence never stop a cast.

**Life Domain.** From level 3 a Life Cleric's Disciple of Life adds 2 + the
slot's level to either spell, and Cure Wounds is always prepared
([Cleric](FEATS-GUIDE.md#docs-cleric)).

**Out of combat.** Both are offered in the Camp dialog's Cast / Use list
([CLASS-3](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-3-2026-10-05-holy-water-and-casting-outside-combat)).


<a id="healing-spells-routes"></a>
### Routes

| Route | Cure Wounds | Healing Word | Ability |
| --- | --- | --- | --- |
| Cleric | yes | yes | Wisdom |
| Bard | yes | yes | Charisma |
| Druid | yes | yes | Wisdom |
| Paladin | yes | — | Charisma |
| Ranger | yes | — | Wisdom |
| Magic Initiate (Cleric or Druid list), slot or free cast | yes | yes | The feat's ability |


<a id="healing-spells-beyond-level-4"></a>
### Beyond level 4

Slots above level 2 came with character levels 5 to 15
([#176](https://github.com/stdarg/OpenGoldBox/issues/176),
[#177](https://github.com/stdarg/OpenGoldBox/issues/177)); each slot level adds
2d8 or 2d4.

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/4821caa349e37b1f0c1231f1fe2b5b170ec2ea63/docs/DOCUMENTATION-HISTORY.md#healing-spells).

<a id="poison-spray"></a>
## Poison Spray

<a id="poison-spray-rules-and-player-controls"></a>
### Rules and player controls

Authority: [SRD 5.2.1 p. 153](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=153).
Poison Spray uses an Action to make a ranged spell
attack against a creature within 30 feet. A hit deals 1d12 Poison damage through
character level 4. It uses the casting ability and proficiency, doubles damage
dice on a critical hit, applies typed defenses, and does not impose Poisoned or
request a Constitution save. A living ally, the caster, or an unconscious creature
is eligible; dead creatures and blocked paths are rejected. Existing
untrained-armor, action, sight and adjacent-hostile attack rules apply.

Attacks against a creature at zero HP now include the Unconscious/Prone attack
modifiers: Advantage, canceled by Prone's Disadvantage beyond five feet; a hit
within five feet is critical even when its natural roll is below 20. The actual
roll remains in the log. This does not complete the broader condition lifecycle
in #35, including remaining Prone after regaining consciousness.

Wizard creation has a Spell Choices step after Training and before Name.
Labeled, keyboard-accessible Fire Bolt and Poison Spray checkboxes show the
selection count and pending entitlement. Back retains selections. Newly created
characters start with explicit choices; missing catalog choices stay pending.
Preset Wizards receive both available cantrips. Magic Missile remains the existing spellbook preset.
Book and preparation choices came later with #37, closed 2026-09-25; see
[Wizard learning and preparation](#wizard-spell-choices).

The main combat row uses the approved [Spell dropdown and Cast button](SPELLCASTING-GUIDE.md#docs-cantrip-controls)
below End Turn/Grip, to the right of Dash/Adrenaline Rush. It lists only known
cantrips; Cast is disabled when the selected spell is unavailable. Rules snapshots
report knowledge separately from current casting eligibility.
Poison Spray participates in the existing keyboard action cycle. In its targeting
mode, clicking a legal ally casts at that ally rather than changing party selection.
No player combat-save controls are added. The old standalone combat demo retains
its existing controls; the shared creation step is available in both creators.


<a id="poison-spray-routes-through-level-4"></a>
### Routes through level 4

Poison Spray is complete through character level 4 for every route the game
has (2026-10-13, [#202](https://github.com/stdarg/OpenGoldBox/issues/202)). Each
casts with its own ability:

| Route | Ability | Evidence |
| --- | --- | --- |
| Wizard, levels 1–4 | Intelligence | [poison_spray_tests.cpp](../tests/poison_spray_tests.cpp) |
| Sorcerer | Charisma | [sorcerer_cantrip_tests.cpp](../tests/sorcerer_cantrip_tests.cpp) |
| Warlock | Charisma | [warlock_poison_checks.h](../tests/warlock_poison_checks.h) |
| Druid, including Magician's extra cantrip | Wisdom | [druid_tests.cpp](../tests/druid_tests.cpp) |
| Ranger's Druidic Warrior, level 2 | Wisdom | [ranger_choices_checks.h](../tests/ranger_choices_checks.h) |
| Magic Initiate (Druid or Wizard list) | The feat's ability | [Magic Initiate](FEATS-GUIDE.md#docs-magic-initiate) |

Later routes: an Abyssal Tiefling
([#73](https://github.com/stdarg/OpenGoldBox/issues/73)) knows Poison Spray, and
a High Elf ([#67](https://github.com/stdarg/OpenGoldBox/issues/67)) or a Pact of
the Tome ([#161](https://github.com/stdarg/OpenGoldBox/issues/161)) can choose it.

Spells have no components
([CLASS-11](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-11-2026-10-06-no-spell-components)), so no
speech or hand blocker applies. Damage above level 4 follows
[cantrip damage by level](SPELLCASTING-GUIDE.md#docs-spell-slots-cantrip-damage-by-level).

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/4821caa349e37b1f0c1231f1fe2b5b170ec2ea63/docs/DOCUMENTATION-HISTORY.md#poison-spray).

<a id="ray-of-frost"></a>
## Ray Of Frost

<a id="ray-of-frost-behavior-and-access"></a>
### Behavior and access

An explicitly learned Ray of Frost uses the Wizard's Intelligence for a ranged
spell attack against a creature within 60 feet. It spends the Magic action,
deals 1d8 Cold damage on a hit, and reduces Speed by 10 feet until the start of
the caster's next turn. Critical hits double the weapon-independent damage dice;
Cold resistance, vulnerability and immunity use the shared damage resolver.
A hit still slows a Cold-immune creature. Misses do not apply the effect.

Independent applications retain caster identity, encounter scope and duration.
Their Speed penalties do not stack. Expiring one application leaves the others
active. Speed floors at zero. Movement spent remains spent when the penalty
starts or ends; ordinary Dash and Adrenaline Rush add the current reduced Speed.

The approved Spell Choices step includes Ray of Frost alongside Fire Bolt and
Poison Spray. Unfilled choices retain the existing pending flow. New preset
Wizards receive all three supported choices. The approved Spell dropdown and Cast button expose the learned spell,
including legal ally/self targeting without changing party selection. Keyboard
activation and translated labels use the established controls.


<a id="ray-of-frost-routes-through-level-4"></a>
### Routes through level 4

Ray of Frost is complete through character level 4 for every route the game
has (2026-10-13, [#205](https://github.com/stdarg/OpenGoldBox/issues/205)):

| Route | Ability | Evidence |
| --- | --- | --- |
| Wizard, levels 1–4 | Intelligence | [ray_of_frost_tests.cpp](../tests/ray_of_frost_tests.cpp) |
| Sorcerer | Charisma | [sorcerer_cantrip_tests.cpp](../tests/sorcerer_cantrip_tests.cpp), [Sorcerer Cantrips](SPELLCASTING-GUIDE.md#sorcerer-cantrips) |
| Polar Land Druid, level 3, always prepared | Wisdom | [druid_tests.cpp](../tests/druid_tests.cpp) |
| Magic Initiate (Wizard list) | The feat's ability | [magic_initiate_tests.cpp](../tests/magic_initiate_tests.cpp) |

Later routes: a High Elf ([#67](https://github.com/stdarg/OpenGoldBox/issues/67))
or a Pact of the Tome ([#161](https://github.com/stdarg/OpenGoldBox/issues/161))
can choose it.

Spells have no components
([CLASS-11](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-11-2026-10-06-no-spell-components)), so no
speech or hand blocker applies. Damage above level 4 follows
[cantrip damage by level](SPELLCASTING-GUIDE.md#docs-spell-slots-cantrip-damage-by-level).

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/4821caa349e37b1f0c1231f1fe2b5b170ec2ea63/docs/DOCUMENTATION-HISTORY.md#ray-of-frost).

<a id="sacred-flame"></a>
## Sacred Flame

<a id="sacred-flame-rules-and-controls"></a>
### Rules and controls

Authority: [SRD 5.2.1 pp. 36–37, 159, 191](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf).
Sacred Flame uses an Action. A visible, living
creature within 60 feet makes a Dexterity save against 8 + proficiency bonus +
Wisdom modifier. Failure deals 1d8 Radiant damage, 2d8 from character level 5
and 3d8 from level 11; success deals none. Typed defenses apply. This is a saving throw, so natural
1/20 have no automatic result, damage gains no ability modifier or critical
dice, and adjacent enemies do not impose ranged-attack Disadvantage.

The shared spell-save query now automatically fails Strength/Dexterity saves
for creatures at zero HP, without consuming a save roll. Sacred Flame damage
at zero HP causes one death-save failure, including within five feet. Existing
Dodge and untrained-armor Dexterity-save modifiers apply. Dead targets, total
cover and lack of sight are rejected; a Blinded caster cannot target even self.
Untrained armor also restricts casting.

Cleric creation uses the existing Spell Choices step after Training and before
Name. Sacred Flame has a labeled checkbox, keyboard access and selection counts.
Back retains selections; changing class clears invalid choices and hides their
checkboxes. The base entitlement is three cantrips, increasing to four at level
4 and five at level 10. Missing catalog choices remain pending. Preset Clerics receive the supported
choice. Grants carry the source
`class:cleric:spellcasting` and acquisition level 1.

The main combat row lists Sacred Flame in the approved [Spell dropdown](SPELLCASTING-GUIDE.md#docs-cantrip-controls)
when the current Cleric knows it. Cast is disabled when casting is unavailable;
the existing keyboard action cycle remains. Selecting the spell and pressing
Cast highlights legal creatures, including allies and the caster. Clicking an
eligible ally casts without changing party selection. The standalone combat
demo retains its existing layout; both creators share the spell-choice control.

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/4821caa349e37b1f0c1231f1fe2b5b170ec2ea63/docs/DOCUMENTATION-HISTORY.md#sacred-flame).

<a id="shocking-grasp"></a>
## Shocking Grasp

Rules 0.6.38 delivers the ordinary Wizard path in
[#226](https://github.com/stdarg/OpenGoldBox/issues/226), a child of
[#223](https://github.com/stdarg/OpenGoldBox/issues/223).
Authority: [SRD 5.2.1 p.162](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=162).

The approved shared Spell Choices step includes Shocking Grasp. It requires an
explicit Wizard cantrip grant and uses Intelligence plus proficiency. The existing
Spell dropdown and Cast controls target living creatures at Touch range (five
feet on this grid), including allies/self. Weapon reach does not extend Touch.
The Magic action deals 1d8 Lightning on a melee spell hit through levels 1–4;
critical hits double dice. There is no damage ability modifier, metal-armor
Advantage, adjacent-hostile ranged Disadvantage, saving throw or Concentration.
Existing typed defenses and armor training apply.

A hit prevents only Opportunity Attacks until the **target's** next turn, even
if Lightning immunity prevents damage. It neither consumes nor refunds a Reaction.
Other enemies still interrupt movement. Reaction decisions and interrupted routes
preserve the effect's remaining time without advancing the turn clock. Multiple
applications keep source identities and expiry times; suppression is Boolean.
Turn entry also clears an imported suppression on the acting target. Outside
combat the existing six-second-round timeline expires the remaining duration;
camping/inn rests expire it before normal saving.

Profile recipes validate the new spell and grant. Effect state (FX9)
represents sourced suppression alongside existing blindness/Ray of Frost effects.
No player combat saving controls were added.

Evidence: [native](../tests/shocking_grasp_tests.cpp),
[creator](../tests/shocking_cantrip_view_tests.gd),
[combat controls](../tests/shocking_view_tests.gd). Checks cover ordinary attained
Wizard levels 1–4, independent damage/RNG/Intelligence values, typed defenses,
critical/miss outcomes, actual metal armor, previously spent Reactions,
interrupted movement, exact target-turn expiration, mixed codec validation,
atomic rejection, PC/NPC handoff and rest-save-reload.

Routes through level 4 (2026-10-13):

| Route | Ability | Evidence |
| --- | --- | --- |
| Wizard, levels 1–4 | Intelligence | [shocking_grasp_tests.cpp](../tests/shocking_grasp_tests.cpp) |
| Sorcerer | Charisma | [sorcerer_cantrip_tests.cpp](../tests/sorcerer_cantrip_tests.cpp), [Sorcerer Cantrips](SPELLCASTING-GUIDE.md#sorcerer-cantrips) |
| Temperate Land Druid, level 3, always prepared | Wisdom | [druid_tests.cpp](../tests/druid_tests.cpp) |
| Magic Initiate (Wizard list) | The feat's ability | [Magic Initiate](FEATS-GUIDE.md#docs-magic-initiate) |

[#223](https://github.com/stdarg/OpenGoldBox/issues/223) asks for every route. The
High Elf's cantrip ([#67](https://github.com/stdarg/OpenGoldBox/issues/67)) and
Pact of the Tome ([#161](https://github.com/stdarg/OpenGoldBox/issues/161)) can now
choose it too. Spells have no components
([CLASS-11](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-11-2026-10-06-no-spell-components)), so no
speech or hand blocker applies; damage gains a die at levels 5 and 11.

The dated test counts and render evidence are preserved in the historical record below.

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/4821caa349e37b1f0c1231f1fe2b5b170ec2ea63/docs/DOCUMENTATION-HISTORY.md#shocking-grasp).

<a id="sorcerer-cantrips"></a>
## Sorcerer Cantrips

Rules 0.6.40 / PC28 implements [#228](https://github.com/stdarg/OpenGoldBox/issues/228),
a bounded child of [Sorcerer spellcasting #132](https://github.com/stdarg/OpenGoldBox/issues/132).
Authority: [SRD 5.2.1 pp.64–65,67](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf):
four starting cantrips and Charisma spellcasting. At 0.6.40 the eligible catalog
contained Fire Bolt, Poison Spray, Ray of Frost and Shocking Grasp. This is not the
complete sixteen-cantrip Sorcerer catalog.

Q27 approved the existing Spell Choices step, keyboard checkbox selection, counts,
Back preservation, pre-generated preset choices and shared Spell/Cast controls.
Choices record `class:sorcerer:spellcasting` at acquisition level one. Duplicates,
foreign spells/sources, wrong acquisition levels and mismatched spell lists reject.
Missing choices remain pending. The character sheet lists learned cantrips and Charisma provenance.

All four spells use Charisma plus proficiency for attacks. Shared rules retain
typed damage, criticals, range/line of effect, armor restrictions,
and adjacent hostile Disadvantage for ranged spells. Shocking Grasp uses a melee
spell attack. Its hit suppresses Opportunity Attacks until the target's next turn,
without spending the Reaction. Ray of Frost reduces Speed by 10 feet until the
caster's next turn. Both effects apply on a hit even through damage immunity.
Only the Magic action is spent. Other resource pools remain unchanged.

Profile recipes validate the new source and use Charisma for Sorcerers.
No player combat saving controls were added. Player saving follows [SAVE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-save-1-2026-10-25-save-wherever-exploration-is-idle): wherever exploration is idle, never in combat.

Evidence: [native checks](../tests/sorcerer_cantrip_tests.cpp),
[creator checks](../tests/sorcerer_cantrip_view_tests.gd) and
[combat checks](../tests/sorcerer_view_tests.gd). Native cases use independent
fixed hit/miss/critical rolls and distinguish Charisma 18 from Intelligence 15,
d8/d10/d12 damage, typed defenses, source validation, effect expiration, illegal
command atomicity, PC/recruited-NPC handoff and rest/save reconstruction.
Creator/combat checks cover keyboard selection,
Back, all four spells, ally targeting and English/Spanish layouts at 1120×800
and 1920×1080.

The rest of #132 (more Sorcerer cantrips, leveled spells and slots, Innate
Sorcery, advancement to level 15 and replacement choices) is in
[Sorcerer](FEATS-GUIDE.md#docs-sorcerer). Spells have no components
([CLASS-11](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-11-2026-10-06-no-spell-components)).
All four cantrips can target allied creatures and the caster; Fire Bolt gained
this in rules 0.6.160 ([Fire Bolt](SPELLCASTING-GUIDE.md#fire-bolt)). This increment closes no parent spell
or class conformance claim.

The dated test counts and render evidence are preserved in the historical record below.

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/4821caa349e37b1f0c1231f1fe2b5b170ec2ea63/docs/DOCUMENTATION-HISTORY.md#sorcerer-cantrips).

<a id="warlock-poison-spray"></a>
## Warlock Poison Spray

Rules 0.6.39 delivers [#227](https://github.com/stdarg/OpenGoldBox/issues/227), a child
of [Poison Spray #202](https://github.com/stdarg/OpenGoldBox/issues/202) and
[Pact Magic #160](https://github.com/stdarg/OpenGoldBox/issues/160).
Authority: [SRD 5.2.1 pp.75,153](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf).

The approved Q26 Warlock Spell Choices pattern now lists Eldritch Blast and Poison
Spray. Players can fill both starting cantrip choices; new presets pre-generate
both. Missing choices remain pending under the existing selection policy.
No independent control layout or behavior was introduced.

Poison Spray records a level-one `class:warlock:pact_magic` cantrip grant. The
existing spell rules use the Warlock's Charisma plus proficiency for a ranged
spell attack against a living creature within 30 feet, dealing 1d12 Poison on a
hit. Criticals, typed defenses, line of effect, adjacent-hostile Disadvantage
and armor restrictions use the existing implementation. Only the
Magic action is spent. The approved Spell dropdown/Cast can choose either learned
cantrip; ally targeting preserves party selection and keyboard access.

Profile recipes admit the Warlock Poison Spray spell/source combination. No player combat saving was
introduced; normal rest/save behavior retains both newly chosen spells.

Evidence: [native Warlock grant/attack/persistence checks](../tests/warlock_poison_checks.h)
run in the existing [cantrip harness](../tests/eldritch_blast_tests.cpp), alongside
[creator](../tests/warlock_cantrip_view_tests.gd) and
[combat](../tests/eldritch_view_tests.gd) checks. Native cases independently verify
Charisma 18 rather than Intelligence 15, d12 12 versus the same seed's d10 8,
critical/miss/typed defenses, rejection without mutation, explicit choices,
PC/NPC campaign handoff and Short/Long Rest save-reload.

This delivered the **Warlock level-one** source. Higher Warlock levels and full
Pact Magic came later (#160; see [Warlock](FEATS-GUIDE.md#docs-warlock)), as did the Druid #152,
Sorcerer #132, High Elf #67, Abyssal Tiefling #73, Magic Initiate #75, Tome #161,
Magician #152 and Druidic Warrior #147 integrations; parent #202 is closed.
Speech/component enforcement #39 is not planned: spells have no components
([CLASS-11](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-11-2026-10-06-no-spell-components)). The Wizard
path remains documented in [Poison Spray](SPELLCASTING-GUIDE.md#poison-spray). Cantrip damage by
character level is done ([Spell slots](SPELLCASTING-GUIDE.md#docs-spell-slots-cantrip-damage-by-level)).

The dated test counts and render evidence are preserved in the historical record below.

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/4821caa349e37b1f0c1231f1fe2b5b170ec2ea63/docs/DOCUMENTATION-HISTORY.md#warlock-poison-spray).

<a id="spell-access"></a>
## Spell Access

<a id="spell-access-implemented-scope"></a>
### Implemented scope

Wizard knowledge, preparation and casting access are separate. Learned cantrips do not use spell slots; a leveled spell must be prepared and use an available slot. Changing preparation retains learned book entries and their acquisition levels. An empty preparation does not silently enable Magic Missile. Current spell selection and level progression are described in [Wizard](FEATS-GUIDE.md#docs-wizard).

The rules module derives `SpellAccess` from the existing `FeatureGrant` ledger
and `CharacterSheet.prepared_spells`. Each spell grant has an ID, the source
`class:wizard:spellcasting`, an acquisition level, and an `access` choice of
`cantrip` or `spellbook`. Validation rejects duplicates, wrong sources,
unavailable acquisition levels, malformed choices, and preparation of a spell
absent from the book. No pointer ownership or additional runtime is introduced.

| Wizard level | Cantrip entitlement | Total book selections from levels | Prepared entitlement |
| --- | --- | --- | --- |
| 1 | 3 | 6 | 4 |
| 2 | 3 | 8 | 5 |
| 3 | 3 | 10 | 6 |
| 4 | 4 | 12 | 7 |

These rows document the level-one through level-four entitlement. Later levels are described in [Wizard](FEATS-GUIDE.md#docs-wizard) and [spell slots](SPELLCASTING-GUIDE.md#docs-spell-slots). The initial catalog shortage is historical; the original record preserves its pending-choice behavior.


<a id="spell-access-cleric-extension"></a>
### Cleric extension

Rules 0.6.23 adds a sourced starting Sacred Flame choice using the same control.
Cleric grants use `class:cleric:spellcasting`; the base cantrip entitlement is
3 through level 3 and 4 at level 4. Presets receive the supported choice.
Leveled preparation and Divine Order are in
[Cleric preparation](SPELLCASTING-GUIDE.md#cleric-preparation). See [Sacred Flame](SPELLCASTING-GUIDE.md#sacred-flame).


<a id="spell-access-persistence"></a>
### Persistence

**PC44** combat recipes store an explicit spell ID list; the existing grant
section contains the spell sources and the spell list must agree with them.
Campaign saves store explicit starting cantrip choices. Campaigns replay creation
and recorded advancement to reconstruct knowledge, including now-unprepared
spells, then validate their grant ledger. Missing choices remain pending.
Loading does not replenish resources or roll dice. See [saves](CAMPAIGN-GUIDE.md#docs-saves-save-versions-and-migration).

Campaign saves and reloads preserve wounds,
equipment, spent slots, Hit Dice, Adrenaline Rush, Temporary HP and clocks.
Player saving follows [SAVE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-save-1-2026-10-25-save-wherever-exploration-is-idle): wherever exploration is idle, never in combat.

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/4821caa349e37b1f0c1231f1fe2b5b170ec2ea63/docs/DOCUMENTATION-HISTORY.md#spell-access).

## Consolidated topics

- [Shared combat cantrip controls](#docs-cantrip-controls)
- [Concentration implementation](#docs-concentration)
- [Inflict Wounds](#docs-inflict-wounds)
- [Spell components](#docs-spell-components)
- [Spell slots by level](#docs-spell-slots)


<a id="docs-cantrip-controls"></a>
## Shared combat cantrip controls

Approved in question 18 as preparation for [Ray of Frost #205](https://github.com/stdarg/OpenGoldBox/issues/205).
The main game's Spell dropdown and Cast button replace the individual Fire Bolt,
Poison Spray and Sacred Flame buttons. They occupy the existing row to the right
of Adrenaline Rush; Action Surge occupies that space for eligible Fighters.
Fighters can now know cantrips, through Magic Initiate (an Acolyte or Sage) and
through multiclassing; both controls must fit without overlap.

The dropdown lists only the current actor's known cantrips. Cast follows the
selected spell's native legal-command availability, including spent actions and
component restrictions. Knowledge remains visible when casting is unavailable.
Choosing a spell does not consume an action and cancels previous targeting;
pressing Cast highlights legal targets. A legal target click submits the same
native command used previously. Poison Spray and Sacred Flame retain their
approved ally-targeting behavior. The existing A/Space cycle also remains.

Both controls use standard Godot styling and keyboard focus. Enter/arrow keys
operate the dropdown; focused Enter/Space operates Cast without ending the turn.
Selection survives unrelated refreshes, and changing actors/knowledge removes
choices that no longer apply. Stable spell IDs are stored as item metadata;
labels are localized. No SRD costs or eligibility rules are duplicated in UI.
Rules 0.6.25 adds the sourced [Ray of Frost](SPELLCASTING-GUIDE.md#ray-of-frost) choice to this list.

Rules, grants and save formats are unchanged. No combat saving controls are
exposed. The demo's combat launcher opens the game's own combat screen. Ray of Frost's further source/component integrations were completed under #205.

<a id="docs-cantrip-controls-verification"></a>
### Verification

Nine affected Godot checks and their six native fixture prerequisites passed.
[Poison Spray](../tests/poison_view_tests.gd) exercises known/unknown/blocked
choices, keyboard dropdown selection, Cast and ally clicks; [Sacred Flame](../tests/sacred_view_tests.gd)
also exercises A/Space casting. Component, Action Surge, Adrenaline Rush, Savage
Attacker, Grip, opportunity and general combat checks cover neighboring behavior.
English/Spanish rows were rendered at 1120×800 and 1920×1080; localization
validation covers 739 messages. The existing game extension was rebuilt.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/4821caa349e37b1f0c1231f1fe2b5b170ec2ea63/docs/CANTRIP-CONTROLS.md).

<a id="docs-concentration"></a>
## Concentration implementation

[Foundation #207](https://github.com/stdarg/OpenGoldBox/issues/207) implements shared
value-owned transitions in [concentration.h](../src/OpenGold.Rules.Srd5/src/concentration.h).
Authority: [SRD 5.2.1 p. 179](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=179).

Each owner has at most one active application, identified by encounter scope,
caster and application ID. Beginning another effect returns the old source for
cleanup, including recasts. Validation runs before replacement. Integration must
call this at the start of a new concentration spell's casting, not after its hit
or save resolves; invalid commands must be rejected before starting the cast.

Expiry, voluntary release and incapacitation return the ended source. Damage
uses the existing Constitution saving throw machinery, including advantage and
disadvantage. DC is half damage rounded down, bounded to 10–30. Zero damage and
inactive concentration do not roll; incapacitation/death ends without a save.
The caller supplies damage after defenses and before Temporary HP absorption,
and supplies the resulting incapacitated/dead state. A natural 1 or 20 does not
supersede the saving throw total. No actor ownership or combat pointers are held.

[Tests](../tests/concentration_tests.cpp) cover source replacement, invalid-input
atomicity, separate owners/scopes, Silence's 600,000 ms duration, exact expiry
and time partitioning, DC boundaries, save outcomes, modifier cancellation, RNG
draw counts and cleanup identity. Concentration, status-effect and Ray of Frost
focused tests pass. This isolated helper does not change existing gameplay,
save formats or module version.

<a id="docs-concentration-concentration-subrecord"></a>
### Concentration subrecord

The isolated `CN1` reader/writer preserves empty state or the application scope,
ID, caster and exact remaining milliseconds. It parses into a fresh value,
rejecting unknown versions, invalid presence flags, zero identifiers/duration,
negative or overflowing numbers and malformed tokens. Tests verify canonical
bytes and identical save/RNG/expiry continuation after a round trip.

Combat checkpoints now embed it (below); campaign saves do not. The enclosing reader must
validate the caster against the owner, the application against the area/effect
registry, and duration against the named spell. It must reject trailing fields
at its own record boundary. The initial isolated helper did not change the
campaign format. Any later change to persisted state follows the current
[save schema and migration requirements](CAMPAIGN-GUIDE.md#docs-saves-save-versions-and-migration);
the original pre-release in-place-format policy is historical.

<a id="docs-concentration-combat-integration"></a>
### Combat integration

Rules 0.6.69 first used this state in combat for Shield of Faith and Heroism.
Every Concentration spell in `spell_table.h` now shares it: one Concentration
spell per caster, the damage save, ending when the caster is Incapacitated or
drops to 0 Hit Points, expiry with combat time, and `CN1` embedded in each
actor of combat checkpoints. Ending Concentration ends the spell's effects on
every creature and removes its area. Concentration ends when the combat ends;
it is not kept in campaign saves. See [Paladin](FEATS-GUIDE.md#docs-paladin-buffs-and-concentration).

The [representative encounter](CAMPAIGN-GUIDE.md#rules-representative-encounter) shows a Web
held by Concentration freeing two creatures at once when a hit breaks it, and
a restored checkpoint continuing in step with the original session.

#38 (the lifecycle) is closed. Silence (#208) and its campaign carry-over (#209)
were closed as not planned under
[SCOPE-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-scope-2-2026-09-30-exploration-halves-and-marginal-features),
and speech-blocking sources (#39) under
[SCOPE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-scope-1-2026-09-30-level-cap-deferrals-and-rare-situations);
Silence is now an ordinary spell (`silence_checks` in
[cleric_channel_tests.cpp](../tests/cleric_channel_tests.cpp)).

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/4821caa349e37b1f0c1231f1fe2b5b170ec2ea63/docs/CONCENTRATION.md).

<a id="docs-inflict-wounds"></a>
## Inflict Wounds

Issue [#230](https://github.com/stdarg/OpenGoldBox/issues/230). Cleric level-one
spell, SRD 5.2.1 p. 143. Rules module 0.6.64.

<a id="docs-inflict-wounds-rules"></a>
### Rules

- Action; Touch (an enemy within 5 feet).
- The target makes a Constitution saving throw against the caster's spell save
  DC. It takes 2d10 Necrotic damage on a failure, or half the same roll,
  rounded down, on a success. Halving comes before resistance or vulnerability.
- From a level-two slot (`inflict_wounds_2`) the damage is 3d10.

The earlier row was the 2014 version: a melee spell attack for 3d10. The
generic `save_damage` pattern gains a `half_on_success` flag; Sacred Flame keeps
dealing nothing on a success.

<a id="docs-inflict-wounds-in-the-game"></a>
### In the game

A Cleric with Inflict Wounds prepared reaches it like the other leveled spells:
A cycles to it, then click a highlighted enemy or press Space. The Spell
dropdown still lists cantrips only. The automatic combat policy, used for
enemies, checks and the balance tool, now casts it before a melee attack when
no ally needs healing.

<a id="docs-inflict-wounds-verification"></a>
### Verification

- `opengold_inflict_wounds_tests`: with a forced failing and succeeding save
  and the same dice, full and half damage on level-one and level-two slots, and
  Touch range.
- `opengold_godot_inflict`: in English and Spanish, the A cycle selects
  Inflict Wounds beside an enemy, a click casts it, and the spent Action ends
  further casting.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/4821caa349e37b1f0c1231f1fe2b5b170ec2ea63/docs/INFLICT-WOUNDS.md).

<a id="docs-spell-components"></a>
## Spell components

**Spells have no components** ([CLASS-11](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-11-2026-10-06-no-spell-components)).
Verbal, Somatic and Material components and spellcasting focuses are not part
of the rules. A caster with a weapon, wand or shield in hand casts any spell it
can otherwise cast; standing in Silence does not stop a spell; no material
needs to be carried, paid for or consumed.

What still limits casting:

- Untrained armor prevents all spellcasting.
- A raging Barbarian casts no spells, and a Druid in Wild Shape casts none.
- Slots, prepared spells, the action economy, range and sight work as before.

Consequences:

- **Silence** still makes Thunder damage harmless inside its sphere and is
  still shown on the battlefield, but it no longer stops smites, Hunter's
  Mark, Armor of Shadows, Shield, Spiritual Weapon's attack or any other spell.
- **Subtle Spell** is no longer offered as a Metamagic option, since it only
  removed components. A Sorcerer who chose it before keeps a valid save; the
  option does nothing and cannot be readied.
- The character sheet no longer notes that a weapon and shield occupy both
  hands.

<a id="docs-spell-components-history"></a>
### History

From rules 0.6.21 ([#201](https://github.com/stdarg/OpenGoldBox/issues/201)) to
0.6.128 each spell recorded its Verbal and Somatic components: a weapon or wand
together with a shield blocked Somatic spells, and Silence blocked Verbal ones.
Material components were never enforced. Rules 0.6.129 removes all of it. No
save data changes: campaign and combat saves load and play under the new rule.

<a id="docs-spell-components-verification"></a>
### Verification

`opengold_spell_component_tests` checks that every combination of weapon, wand
and shield leaves every live spell command available with its normal costs,
that untrained armor still blocks casting, and that a Cleric with mace and
shield casts in a campaign encounter. `opengold_spell_table_tests` checks every
spell row with a quarterstaff and shield in hand. `opengold_cleric_channel_tests`
casts Sacred Flame from inside Silence. `tests/spell_component_view_tests.gd`
checks that the game's spell controls and keyboard cycle offer casting with
full hands.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/4821caa349e37b1f0c1231f1fe2b5b170ec2ea63/docs/SPELL-COMPONENTS.md).

<a id="docs-spell-slots"></a>
## Spell slots by level

Part of [#176](https://github.com/stdarg/OpenGoldBox/issues/176) (levels 5–15).

<a id="docs-spell-slots-slots"></a>
### Slots

- Each character keeps spell slots of levels 1 to 9, filled from SRD 5.2.1's
  class tables through class level 15: the full casters (Bard, Cleric, Druid,
  Sorcerer, Wizard), the Paladin and Ranger, and the Warlock's Pact Magic,
  whose slots are all of one level (level 2 from Warlock 3, 3 from 5, 4 from 7,
  5 from 9; three slots from 11). Only the classes whose cap allows it reach
  the higher rows.
- **A multiclass character** ([MULTI-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-multi-1-2026-11-05-multiclassing))
  with one Spellcasting class keeps that class's table at its own level. With
  two or more it adds their levels, a Paladin's and a Ranger's at half rounded
  up, and reads the full casters' table at that level, the SRD's Multiclass
  Spellcaster table: a Cleric 1 / Wizard 2 has four level-1 and two level-2
  slots. A Warlock's Pact Magic slots join them at their level; a Short Rest
  gives back as many of that level as Pact Magic has, and Magical Cunning half
  of them, rounded up.
- The vital state (`SRD13`) and the combat checkpoint (`OGCOMBAT 77`) store
  all nine counts. The rest screen lists a pool for each level the character
  has ("Level-three spell slots").
- One slot a turn, as before, whatever its level.

<a id="docs-spell-slots-casting-from-a-higher-slot"></a>
### Casting from a higher slot

- A spell is offered at its own level and, beside it, at each higher slot
  level that changes it: more dice, more creatures, a larger area, or a rider
  that grows (Aid +5 Hit Points a level, False Life +5, Ice Knife's burst,
  Magic Weapon +2 from a level-4 slot, Dispel Magic's automatic level).
  "Cure Wounds (level 3 slot)" is the A-cycle entry, verb `cure_wounds_3`.
- A spell a higher slot does not change (Shield of Faith, Protection from Evil
  and Good) is offered only at its own level while those slots last, then at
  the lowest level with a slot left. Before this, a level-1 spell was always
  also offered from a level-2 slot.
- The camp's Cast / Use list follows the same rule.
- The smites follow it after a hit: "Divine Smite (level 3 slot)" deals 4d8.
  Searing Smite's hit and its burn each deal 1d6 more for each level above 1.
  Ensnaring Strike's vines deal 1d6 more a turn for each level above 1; the
  caster carries the count (an `ensnaring` effect) while it concentrates.
- Shield and Hellish Rebuke, cast as Reactions, take the lowest slot left;
  Hellish Rebuke deals 1d10 more for each level above 1.
- Upcast rules added with the Paladin: Heroism takes one more creature per
  level above 1, Prayer of Healing heals 1d8 more per level above 2.
- Upcast rules added for levels 5–10 (2026-10-25), from each spell's "Using a
  Higher-Level Spell Slot": one more ray for Scorching Ray; one more creature
  for Hold Person, Hideous Laughter, Blindness, Invisibility and Freedom of
  Movement; 1d8 more for Shatter and Mind Spike; and later damage that
  remembers the slot it was cast with: Spiritual Weapon's strikes (1d8),
  Flaming Sphere (1d6), Moonbeam (1d10), Heat Metal (1d8), Flame Blade (1d6),
  Dragon's Breath (1d6) and Acid Arrow's hit and burn (1d4). Heal's 10 more
  Hit Points, Giant Insect's and Summon Dragon's stat blocks, Animate
  Objects' Slam and the Globe of Invulnerability's warded levels already grew
  with the slot but were only offered there once the lower slots were spent;
  they are offered at each level now. Bestow Curse is offered from a level-5
  slot, which needs no Concentration. A later burn's slot is kept on its area
  (`slot`) or on its effect (the effect state's `slot`, FX9).
- A label "X (level N slot)" with no Spanish entry of its own is translated as
  the spell's name plus "(espacio de nivel N)".

<a id="docs-spell-slots-spellcasting-modifier"></a>
### Spellcasting modifier

Healing, Heroism's Temporary Hit Points and the other features that add the
spellcasting ability modifier used the spell attack bonus minus 2, which was
right only while the Proficiency Bonus was +2. They now subtract the
Proficiency Bonus of the character's level (rules 0.6.205).

Verification: `opengold_paladin_levels_tests` (offers at each level, a
level-3 Cure Wounds and Divine Smite, Protection from Evil and Good at its own
level only), `opengold_spell_table_tests` (the offer baseline) and the save
format tests.

<a id="docs-spell-slots-cantrip-damage-by-level"></a>
### Cantrip damage by level

A cantrip's damage dice grow with the caster's character level (SRD 5.2.1's
Cantrip Upgrade): two dice from level 5, three from 11, four from 17 (Fire
Bolt 2d10 at 5). Eldritch Blast fires a beam for each step instead, each its
own attack roll, aimed one creature at a time as Scorching Ray's rays are
([SPLIT-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-split-1-2026-10-13-aiming-darts-and-rays)); a beam
whose creature has fallen turns to the nearest foe. True Strike adds 1d6
Radiant damage from level 5 (2d6 from 11), and Shillelagh's die becomes a d10
at 5 and a d12 at 11. A Dragonborn's Breath Weapon grows the same way (2d10 at
5, 3d10 at 11). Rules 0.6.215.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/4821caa349e37b1f0c1231f1fe2b5b170ec2ea63/docs/SPELL-SLOTS.md).
